#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "cpu/cpu.h"

struct Memory : IBus {
    std::array<uint8_t, 65536> ram{};

    uint8_t read8(uint16_t address) override { return ram[address]; }
    void write8(uint16_t address, uint8_t value) override { ram[address] = value; }
};

class Game {
public:
    Game() {
        std::ifstream binary("build/chess.bin", std::ios::binary);
        std::ifstream listing("build/chess.lst");
        if (!binary || !listing) {
            throw std::runtime_error("Cannot open assembled CHESS68 and its listing");
        }
        std::copy(std::istreambuf_iterator<char>(binary), {}, memory.ram.begin() + 0x0300);
        for (std::string line; std::getline(listing, line);) {
            std::istringstream fields(line);
            std::string name, address;
            if (fields >> name >> address && address.rfind("A:", 0) == 0) {
                symbols.emplace(name, std::stoul(address.substr(2), nullptr, 16));
            }
        }
    }

    void setup(const std::string &fen) {
        call("reset_position");
        std::istringstream fields(fen);
        std::string pieces, side, castling, ep;
        fields >> pieces >> side >> castling >> ep;
        byte("side") = side == "w" ? 0 : 8;
        byte("castle_rights") = 0;
        const std::string rights = "KQkq";
        for (unsigned i = 0; i < rights.size(); ++i) {
            if (castling.find(rights[i]) != std::string::npos) byte("castle_rights") |= 1 << i;
        }
        byte("en_passant") = ep == "-" ? 0 : 21 + (ep[0] - 'a') + 10 * ('8' - ep[1]);
        unsigned square = 21;
        const std::string codes = " PNBRQK  pnbrqk";
        for (char piece : pieces) {
            if (piece == '/') {
                square += 2;
            } else if (piece >= '1' && piece <= '8') {
                for (int i = 0; i < piece - '0'; ++i) byte("board", square++) = 0;
            } else {
                if (piece == 'K') byte("white_king") = square;
                if (piece == 'k') byte("black_king") = square;
                byte("board", square++) = codes.find(piece);
            }
        }
    }

    unsigned count_moves(int depth) {
        if (depth == 0) return 1;

        const auto before = position();
        unsigned count = 0;
        for (auto [from, to] : generated_moves()) {
            const bool promotes = (byte("board", from) & 7) == 1 && (to <= 28 || to >= 91);
            for (uint8_t piece = promotes ? 2 : 5; piece <= 5; ++piece) {
                select_undo(depth);
                byte("promotion") = piece;
                call("make_move", 0, from, to);
                if (!call("in_check")) {
                    byte("side") ^= 8;
                    count += count_moves(depth - 1);
                    byte("side") ^= 8;
                }
                select_undo(depth);
                call("unmake_move");
                if (position() != before) throw std::runtime_error("Undo changed the position");
            }
        }
        return count;
    }

    void verify_mate_in_one(const char *fen, const char *color) {
        setup(fen);
        if (!call("choose_move") || !call("in_check") || count_moves(1) != 0) {
            throw std::runtime_error(std::string(color) + " missed mate in one");
        }
    }

    void verify_black_underpromotion() {
        setup("k7/8/8/8/8/8/7p/K7 b - - 0 1");
        call("generate", symbols.at("root_moves"));
        constexpr unsigned h2 = 88;
        constexpr unsigned h1 = 98;
        byte("requested_from") = h2;
        byte("requested_to") = h1;
        byte("requested_promo") = 2; // Knight.
        if (!call("play_player") || byte("board", h1) != 10 || byte("side") != 0) {
            throw std::runtime_error("Black pawn did not promote to a black knight");
        }
    }

    void verify_search_levels() {
        setup("7k/8/4p3/3p4/2P5/3Q4/8/K7 w - -");
        const auto before = position();
        for (int mode : {2, 3, 4, 1}) {
            const int depth = mode == 1 ? 2 : mode;
            int runner_up = -127;
            reference_nodes = 0;
            const int optimum = exhaustive_score(depth, 0, 0, &runner_up);
            byte("search_mode") = mode;
            // Force Little Brother's occasional weaker choice.
            byte("random_state") = 2;
            memory.ram[0xbff9] = 1;
            if (!call("choose_move") || static_cast<int8_t>(byte("best_score")) != optimum) {
                throw std::runtime_error("Search score differs from exhaustive minimax");
            }
            const auto visits = search_node_count();
            if (visits <= 1 || visits > reference_nodes || (mode == 1 && visits != reference_nodes)) {
                throw std::runtime_error("Incorrect search node count");
            }
            const int from = byte("best_from");
            const int to = byte("best_to");
            const int score = -exhaustive_score(depth - 1, 1,
                -int(byte("move_gain") / 2) - center(to) + center(from));
            if (score != (mode == 1 ? runner_up : optimum)) {
                throw std::runtime_error("Selected move does not match the search level");
            }
            byte("side") ^= 8;
            const auto undo = symbols.at("root_undo");
            byte("undo") = undo >> 8;
            byte("undo", 1) = undo & 255;
            call("unmake_move");
            if (position() != before) throw std::runtime_error("Search changed the expected position");
        }
    }

private:
    Memory memory;
    Cpu cpu{memory};
    std::unordered_map<std::string, uint16_t> symbols;
    uint64_t reference_nodes = 0;

    uint8_t &byte(const std::string &name, unsigned offset = 0) {
        return memory.ram[symbols.at(name) + offset];
    }

    std::vector<uint8_t> position() {
        const auto board = memory.ram.begin() + symbols.at("board");
        std::vector<uint8_t> bytes(board, board + 120);
        for (auto field : {"side", "white_king", "black_king", "castle_rights", "en_passant"}) {
            bytes.push_back(byte(field));
        }
        return bytes;
    }

    std::vector<std::pair<uint8_t, uint8_t>> generated_moves() {
        const unsigned list = symbols.at("root_moves");
        call("generate", list);
        std::vector<std::pair<uint8_t, uint8_t>> moves;
        for (unsigned offset = list; memory.ram[offset]; offset += 2) {
            moves.emplace_back(memory.ram[offset], memory.ram[offset + 1]);
        }
        return moves;
    }

    static int center(int square) {
        const int file = (square - 21) % 10;
        const int rank = (square - 21) / 10;
        return (std::min(file, 7 - file) + std::min(rank, 7 - rank)) / 4;
    }

    uint64_t search_node_count() {
        uint64_t count = 0;
        for (int i = 5; i >= 0; --i) {
            const int packed = byte("search_nodes", i);
            const int tens = packed >> 4;
            const int units = packed & 15;
            if (tens > 9 || units > 9) throw std::runtime_error("Invalid packed node count");
            count = 100 * count + 10 * tens + units;
        }
        return count;
    }

    int exhaustive_score(int depth, int ply, int evaluation, int *runner_up = nullptr) {
        ++reference_nodes;
        int best = -127;
        for (auto [from, to] : generated_moves()) {
            select_undo(ply);
            byte("promotion") = 5;
            call("make_move", 0, from, to);
            const int gain = byte("move_gain") / 2 + (ply == 0 ? center(to) - center(from) : 0);
            const bool legal = !call("in_check");
            if (legal && depth != 0) {
                byte("side") ^= 8;
                const int score = -exhaustive_score(depth - 1, ply + 1, -evaluation - gain);
                byte("side") ^= 8;
                if (score > best) {
                    if (runner_up) *runner_up = best;
                    best = score;
                } else if (runner_up && score < best && score > *runner_up) {
                    *runner_up = score;
                }
            }
            select_undo(ply);
            call("unmake_move");
            if (legal && depth == 0) return evaluation;
        }
        if (best != -127) return best;
        return call("in_check") ? -120 + ply : 0;
    }

    void select_undo(int depth) {
        // Use separate records in the test's free RAM for each recursive ply.
        byte("undo") = 0x80;
        byte("undo", 1) = depth * 16;
    }

    uint8_t call(const std::string &name, uint16_t x = 0, uint8_t a = 0, uint8_t b = 0) {
        constexpr uint16_t return_pc = 0x9000;
        cpu.s_.pc = symbols.at(name);
        cpu.s_.x = x;
        cpu.s_.a = a;
        cpu.s_.b = b;
        cpu.s_.sp = 0x9ffd;
        memory.ram[0x9ffe] = return_pc >> 8;
        memory.ram[0x9fff] = return_pc & 255;
        for (unsigned step = 0; step < 20000000; ++step) {
            if (cpu.s_.pc == return_pc) return cpu.s_.a;
            cpu.step();
        }
        throw std::runtime_error("Subroutine timed out: " + name);
    }
};

int main() {
    try {
        Game game;
        auto verify = [&](const char *name, const char *fen, std::array<unsigned, 3> counts) {
            game.setup(fen);
            for (unsigned i = 0; i < counts.size(); ++i) {
                const auto actual = game.count_moves(i + 1);
                std::cout << name << " depth " << i + 1 << ": " << actual << '\n';
                if (actual != counts[i]) {
                    throw std::runtime_error("Expected " + std::to_string(counts[i]));
                }
            }
        };
        verify("Initial", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -", {20, 400, 8902});
        verify("Kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -",
               {48, 2039, 97862});
        verify("En passant", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -", {14, 191, 2812});
        verify("Promotion", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq -",
               {6, 264, 9467});
        game.verify_mate_in_one("8/8/8/8/8/5kq1/8/7K b - -", "Black");
        game.verify_mate_in_one("k7/8/1QK5/8/8/8/8/8 w - -", "White");
        game.verify_black_underpromotion();
        game.verify_search_levels();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
