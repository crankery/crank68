// Run from the BASIC directory against the local session image.
#include "flex_harness.h"

int main() {
    try {
        Bus bus;
        Cpu cpu(bus);
        constexpr uint16_t flex_input = 0xBF00; // C68 raw console entry
        const auto basic_input = symbol("build/msbasic.lst", "INCH");
        std::copy_n(bus.disk.begin(), 256, bus.ram.begin() + 0x100);
        cpu.s_.pc = 0x100;

        // The emulator bus keeps disk writes in memory for the test.
        const std::string keys =
            "12,23,26\r1.MSBASIC\rprint int(sin(1)*100+.5)\r"
            "10 print \"old program\"\r"
            "SAVE \"1.C68IOCHK\"\r"
            "10 print \"new program\"\r"
            "SAVE \"1.C68IOCHK\"\rNEW\r"
            "LOAD \"1.C68IOCHK\"\rRUN\r"
            "OPEN \"1.C68BAD.BAS\" FOR OUTPUT AS #4\r"
            "PRINT #4,\"not a numbered line\"\rCLOSE #4\r"
            "LOAD \"1.C68BAD\"\rRUN\r"
            "OPEN \"O\",#1,\"1.C68DATA.DAT\"\r"
            "PRINT #1,CHR$(104)+\"eader\"\rWRITE #1,42,\"A,B\"\rCLOSE #1\r"
            "OPEN \"I\",#2,\"1.C68DATA.DAT\"\r"
            "LINE INPUT #2,H$\rINPUT #2,N,A$\r"
            "PRINT H$+\":\"+A$;N;EOF(2)\r"
            "new\r10 input a$\r20 print a$\rrun\rmixed case @ [9]\r"
            "system\rLIST 1.C68IOCHK.BAS\r";
        size_t next = 0;
        for (unsigned step = 0; step < 20000000; ++step) {
            if ((cpu.s_.pc == flex_input || cpu.s_.pc == basic_input) && bus.input < 0) {
                if (next == keys.size()) break;
                bus.input = uint8_t(keys[next++]);
            }
            cpu.step();
        }

        const auto &output = bus.output;
        require(next == keys.size(), "BASIC session timed out");
        const std::regex startup(
            "\x1b\\[2J\x1b\\[HC68 BASIC VERSION 1.0\r\n"
            "PORTED FROM MITS ALTAIR 680 BASIC 1.1 REV 3.2\r\n"
            "COPYRIGHT 1976 BY MITS INC\r\n"
            "C68 PORT D. HAMILTON 2026\r\n"
            " *[1-9][0-9]* BYTES FREE\r\n(\r\n)?OK\r\n");
        require(std::regex_search(output, startup),
                "Expected clear screen, banner, free memory, and OK in order");
        require(output.find("MEMORY SIZE?") == std::string::npos &&
                output.find("TERMINAL WIDTH?") == std::string::npos &&
                output.find("WANT SIN-COS-TAN-ATN?") == std::string::npos,
                "BASIC prompted for startup settings");
        require(output.find("PRINT INT(SIN(1)*100+.5)\r\n 84 \r\n") != std::string::npos,
                "Trig functions were unavailable at the first BASIC prompt");
        require(output.find("RUN\r\nNEW PROGRAM\r\n") != std::string::npos,
                "Saved replacement did not run after LOAD");
        require(output.find("?SN ERROR\r\nOK\r\nRUN\r\nNEW PROGRAM\r\n") != std::string::npos,
                "Malformed LOAD did not preserve the current program");
        require(output.find("hEADER:A,B 42 -1 ") != std::string::npos,
                "Sequential data, quoting, or EOF round trip failed");
        require(output.find("\r\nMIXED CASE @ [9]\r\n") != std::string::npos,
                "Console INPUT did not uppercase letters and preserve punctuation");
        const auto list = output.find("+++LIST 1.C68IOCHK.BAS");
        require(list != std::string::npos &&
                output.find("10 PRINT \"NEW PROGRAM\"\r\n", list) != std::string::npos,
                "SYSTEM did not return to FLEX with a readable program listing");
        std::cout << "MSBASIC program files, sequential data files, and SYSTEM passed.\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
