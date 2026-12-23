#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "cpu/cpu.h"

struct Memory : IBus {
    std::array<uint8_t, 65536> ram{};
    uint8_t read8(uint16_t addr) override { return ram[addr]; }
    void write8(uint16_t addr, uint8_t value) override { ram[addr] = value; }
};

void require(bool result, const char *message) {
    if (!result) throw std::runtime_error(message);
}

struct Game {
    Memory memory;
    Cpu cpu{memory};
    std::unordered_map<std::string, uint16_t> symbols;

    Game() {
        std::ifstream binary("build/crib.bin", std::ios::binary);
        std::ifstream listing("build/crib.lst");
        require(binary && listing, "Missing assembled game or listing");
        std::copy(std::istreambuf_iterator<char>(binary), {}, memory.ram.begin() + 0x300);
        for (std::string line; std::getline(listing, line);) {
            std::istringstream fields(line);
            std::string label, address;
            if (fields >> label >> address && address.rfind("A:", 0) == 0)
                symbols.emplace(label, std::stoul(address.substr(2), nullptr, 16));
        }
    }

    uint8_t &byte(const char *name, int offset = 0) {
        return memory.ram[symbols.at(name) + offset];
    }

    uint8_t call(const char *name, int x = 0) {
        cpu.s_.pc = symbols.at(name);
        cpu.s_.x = x;
        cpu.s_.sp = 0x9ffd;
        memory.ram[0x9ffe] = 0x90;
        memory.ram[0x9fff] = 0;
        for (int step = 0; step < 20000000; ++step) {
            if (cpu.s_.pc == 0x9000) return cpu.s_.a;
            cpu.step();
        }
        throw std::runtime_error(std::string("Timed out in ") + name);
    }
};

int rank(int card) { return card & 15; }
int value(int card) { return std::min(rank(card), 10); }

int hand_points(std::array<int, 5> cards, bool crib) {
    int points = 0, longest = 0, runs = 0;
    for (int mask = 1; mask < 32; ++mask) {
        std::vector<int> ranks;
        int count = 0;
        for (int i = 0; i < 5; ++i) {
            if (mask & (1 << i)) {
                ranks.push_back(rank(cards[i]));
                count += value(cards[i]);
            }
        }
        if (count == 15) points += 2;
        std::sort(ranks.begin(), ranks.end());
        const int size = ranks.size();
        if (size == 2 && ranks[0] == ranks[1]) points += 2;
        if (size >= 3 && ranks.back() - ranks.front() == size - 1 &&
            std::adjacent_find(ranks.begin(), ranks.end()) == ranks.end()) {
            if (size > longest) {
                longest = size;
                runs = 0;
            }
            if (size == longest) ++runs;
        }
    }
    points += longest * runs;
    const int suit = cards[4] / 16;
    if (std::count(cards.begin(), cards.begin() + 4, suit * 16 + 11)) ++points;
    if (std::all_of(cards.begin(), cards.begin() + 4,
                    [&](int card) { return card / 16 == cards[0] / 16; })) {
        if (cards[0] / 16 == suit) points += 5;
        else if (!crib) points += 4;
    }
    return points;
}

struct Pegging {
    std::array<int, 8> cards{};
    std::vector<int> sequence;
    std::array<int, 2> scores{};
    int count = 0, turn = 0;

    bool legal(int slot) const {
        return cards[slot] && count + value(cards[slot]) <= 31;
    }

    bool can_play(int player) const {
        for (int i = player * 4; i < player * 4 + 4; ++i)
            if (legal(i)) return true;
        return false;
    }

    int play(int slot) {
        require(legal(slot), "Invalid reference move");
        const int actor = turn;
        count += value(cards[slot]);
        sequence.push_back(rank(cards[slot]));
        cards[slot] = 0;
        int points = count == 15 || count == 31 ? 2 : 0;
        const int pairs = std::find_if(sequence.rbegin(), sequence.rend(),
                                      [&](int r) { return r != sequence.back(); }) - sequence.rbegin();
        points += pairs * (pairs - 1);
        for (int size = sequence.size(); size >= 3; --size) {
            std::vector<int> tail(sequence.end() - size, sequence.end());
            std::sort(tail.begin(), tail.end());
            if (tail.back() - tail.front() == size - 1 &&
                std::adjacent_find(tail.begin(), tail.end()) == tail.end()) {
                points += size;
                break;
            }
        }
        if (count == 31 || (!can_play(actor ^ 1) && !can_play(actor))) {
            if (count < 31) ++points;
            count = 0;
            sequence.clear();
        }
        if (can_play(actor ^ 1)) turn ^= 1;
        scores[actor] += points;
        return points;
    }

    int minimax() const {
        if (scores[0] >= 121) return -127;
        if (scores[1] >= 121) return 127;
        if (!can_play(turn)) return scores[1] - scores[0];
        int best = turn ? -127 : 127;
        for (int i = 4 * turn; i < 4 * turn + 4; ++i) {
            if (!legal(i)) continue;
            auto child = *this;
            child.play(i);
            const int score = child.minimax();
            best = turn ? std::max(best, score) : std::min(best, score);
        }
        return best;
    }
};

void verify_hands(Game &game, std::vector<int> &deck, std::mt19937 &random) {
    auto check = [&](std::array<int, 5> cards) {
        for (bool crib : {false, true}) {
            for (int i = 0; i < 5; ++i) game.byte("score_cards", i) = cards[i];
            game.byte("hand_crib") = crib;
            require(game.call("score_hand") == hand_points(cards, crib), "Incorrect hand score");
        }
    };
    check({5, 21, 37, 59, 53});  // 29, including nobs
    check({1, 3, 4, 7, 17});    // Four-card flush in the hand only
    check({1, 3, 4, 7, 13});
    check({7, 23, 8, 9, 25});   // Quadruple run
    for (int i = 0; i < 4000; ++i) {
        std::shuffle(deck.begin(), deck.end(), random);
        check({deck[0], deck[1], deck[2], deck[3], deck[4]});
    }
}

void verify_pegging(Game &game, std::vector<int> &deck, std::mt19937 &random) {
    for (int deal = 0; deal < 250; ++deal) {
        std::shuffle(deck.begin(), deck.end(), random);
        Pegging reference;
        std::copy_n(deck.begin(), 8, reference.cards.begin());
        reference.scores = {deal % 121, (deal * 29) % 121};
        reference.turn = deal % 2;
        game.byte("peg_turn") = 4 * reference.turn;
        game.byte("peg_count") = game.byte("peg_base") = game.byte("peg_len") = 0;
        game.byte("search_hscore") = reference.scores[0];
        game.byte("search_cscore") = reference.scores[1];
        for (int i = 0; i < 8; ++i) game.byte("peg_live", i) = reference.cards[i];
        if (deal < 45) {
            game.call("open_search_window");
            require(static_cast<int8_t>(game.call("minimax")) == reference.minimax(),
                    "Minimax disagrees with exhaustive reference");
        }
        for (int move = 0; move < 8; ++move) {
            std::vector<int> legal;
            for (int i = 4 * reference.turn; i < 4 * reference.turn + 4; ++i)
                if (reference.legal(i)) legal.push_back(i);
            require(!legal.empty(), "No legal card to play");
            const int slot = legal[random() % legal.size()];
            const int points = reference.play(slot);
            game.call("apply_peg", game.symbols.at("peg_live") + slot);
            require(game.byte("peg_points") == points && game.byte("peg_count") == reference.count &&
                    game.byte("peg_turn") == 4 * reference.turn && game.byte("peg_len") == move + 1 &&
                    game.byte("peg_len") - game.byte("peg_base") == reference.sequence.size(),
                    "Incorrect pegging transition");
            for (int i = 0; i < 8; ++i)
                require(game.byte("peg_live", i) == reference.cards[i], "Pegging changed another card");
        }
    }
}

std::string play_game(Game &game) {
    std::string output;
    auto &cpu = game.cpu;
    auto &ram = game.memory.ram;
    ram[0xad0f] = ram[0xbf2a] = ram[0xbf00] = 0x39;  // RTS from mocked FLEX I/O
    cpu.s_.pc = 0x300;
    cpu.s_.sp = 0x9fff;
    int key_stage = 0;
    int wins = 0;
    uint32_t previous_input = 0;
    uint32_t max_delay = 0;
    bool max_after_discard = false;
    size_t last_input_output = 0;
    for (int step = 0; step < 100000000; ++step) {
        if (cpu.s_.pc == 0xad03) {
            require(wins == 2, "Exited before two games ended");
            require(output.find("Pone hand") != std::string::npos &&
                    output.find("Dealer hand") != std::string::npos &&
                    output.find("Crib         ") != std::string::npos, "Missing the show");
            require(output.find("\x1b[?25h") != std::string::npos, "Cursor not restored");
            std::cout << "Longest interval between inputs: " << max_delay << " emulated cycles"
                      << (max_after_discard ? " (discard and opening play)\n" : " (play)\n");
            return output;
        }
        if (cpu.s_.pc == 0xad0f) output += cpu.s_.a;
        if (cpu.s_.pc == 0xbf2a) cpu.s_.cc |= 1;
        if (cpu.s_.pc == 0xbf00) {
            if (cpu.cycles_ - previous_input > max_delay) {
                max_delay = cpu.cycles_ - previous_input;
                max_after_discard = output.find("choosing discards", last_input_output) != std::string::npos;
            }
            last_input_output = output.size();
            previous_input = cpu.cycles_;
            const auto prompt = output.substr(output.rfind("\x1b[23;3H") == std::string::npos
                                                  ? 0 : output.rfind("\x1b[23;3H"));
            cpu.s_.a = 13;
            if (prompt.find("Mark two discards") != std::string::npos) {
                const std::array<char, 3> keys{'1', '2', 13};
                cpu.s_.a = keys[key_stage++ % 3];
            } else if (prompt.find("1-4 Play a card") != std::string::npos) {
                for (int i = 0; i < 4; ++i) {
                    int card = game.byte("peg_live", i);
                    if (card && game.byte("peg_count") + value(card) <= 31) {
                        cpu.s_.a = '1' + i;
                        break;
                    }
                }
            } else if (prompt.find("You win!") != std::string::npos ||
                       prompt.find("Computer wins.") != std::string::npos) {
                cpu.s_.a = ++wins < 2 ? 'n' : 'q';
            }
        }
        cpu.step();
    }
    throw std::runtime_error("Full game timed out, last output: " +
                             output.substr(output.size() > 180 ? output.size() - 180 : 0));
}

int main(int argc, char **argv) {
    try {
        std::vector<int> deck;
        for (int suit = 0; suit < 4; ++suit)
            for (int rank = 1; rank <= 13; ++rank) deck.push_back(16 * suit + rank);
        std::mt19937 random(68);
        Game game;
        verify_hands(game, deck, random);
        verify_pegging(game, deck, random);
        Game match;
        const auto output = play_game(match);
        if (argc > 1) std::ofstream(argv[1], std::ios::binary) << output;
        std::cout << "Hand scoring, pegging, minimax, and two complete games passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
