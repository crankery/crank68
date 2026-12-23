// Boot real C68 FLEX, run the guest executor, and record pre-instruction state.
#include "../../../os/flex2/tests/flex_harness.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

int main(int argc, char **argv) {
  try {
    const std::string test = argc > 1 ? argv[1] : "prompt";
    const bool castle = test != "prompt";
    const bool ansi = test == "splash" || test == "ansi" || test == "ansi-repeat" ||
                      test == "ansi-stairs" || test == "encounter-ansi" || test == "explore-ansi";
    std::string game_keys = test == "training" ? "ET" :
        test == "fighter" ? "ETDAVE~Y~~AA++++++++^AY*ROSTER~" :
        test == "dungeon" ? "ETDAVE~Y~~AA++++++++^AY*ROSTER~L~GADAVE~~~EMLN" :
        test == "forward" ? "ETDAVE~Y~~AA++++++++^AY*ROSTER~L~GADAVE~~~EMLNF" :
        test == "ansi" ? "ETDAVE~Y~~AA++++++++^AY*ROSTER~L~GADAVE~~~EMLNw" :
        test == "ansi-repeat" ? "ETDAVE~Y~~AA++++++++^AY*ROSTER~L~GADAVE~~~EMLNww" :
        test == "ansi-stairs" ? "ETDAVE~Y~~AA++++++++^AY*ROSTER~L~GADAVE~~~EMLW" : "";
    if (test == "encounter" || test == "encounter-ansi")
      game_keys = "ETDAVE~Y~~AA++++++++^AY*ROSTER~L~GADAVE~~~EMLN"
                  "WWWWWWWWRWWWRWWWWK";
    if (test == "explore" || test == "explore-ansi") {
      if (argc < 3) throw std::runtime_error("Usage: build/prompt-test explore 'KEYS' [DISK] (~=RETURN, ^=ESC)");
      game_keys = argv[2];
    }
    for (auto &key : game_keys) {
      if (key == '~') key = '\r';
      if (key == '^') key = 27;
    }
    Bus bus;
    bus.disk = file((test == "explore" || test == "explore-ansi") && argc > 3 ? argv[3] : "build/wiz-test.dsk");
    Cpu cpu(bus);
    const auto *custom_listing = std::getenv("W68_TEST_LISTING");
    const std::filesystem::path listing = custom_listing ? custom_listing : "build/w68.lst";
    const auto output_prefix = (listing.parent_path() / test).string();
    auto sym = [&](const std::string &s) { return symbol(listing.c_str(), s); };
    const auto wait = symbol("../../os/flex2/build/c68flex.lst", "C68INW");
    const auto step = sym("vm_step"), done = sym("input_wait");
    const auto spell_wait = sym("spell_wait");
    const auto maze_help_wait = sym("maze_help_wait");
    const auto splash_wait = sym("splash_wait");
    const auto unitread = sym("csp_unitread");
    const auto unsupported = sym("unsupported"), failed = sym("failed");
    const auto pc = sym("pc"), sid = sym("sid"), proc = sym("proc");
    const auto frames = sym("frame_count"), sp = sym("vm_sp");
    const auto flood_sp = sym("flood_sp"), flood_base = sym("code11_base");
    const auto code1 = sym("code1_base"), overlay = sym("overlay_base");
    const auto val16 = [&](uint16_t a) { return unsigned(bus.ram[a])*256+bus.ram[a+1]; };
    std::ofstream trace(output_prefix+".csv");
    trace << "step,segment,procedure,pc,opcode,frames,depth,tos\n";
    unsigned steps=0;
    unsigned fms_calls=0;
    std::string keys="11,02,26\r";
    size_t next=0;
    bool command=false;
    bool returning_to_flex=false;
    size_t game_next=0;
    unsigned splash_key_at=0;
    size_t splash_output_size=0;
    std::copy_n(bus.disk.begin(),256,bus.ram.begin()+0x100);
    cpu.s_.pc=0x100;
    const auto maze_begin = sym("maze_base"), stack_floor = sym("stack_floor");
    const auto seed_address = sym("rng_seed");
    const auto *seed_text = std::getenv("W68_TEST_SEED");
    for(unsigned n=0;n<600000000;++n) {
      if (ansi && command && !steps && cpu.s_.pc==splash_wait) {
        splash_output_size=bus.output.size();
        splash_key_at=n+(test=="splash" ? 10000 : 1);
      }
      if (splash_key_at && n==splash_key_at) {
        require(!steps && bus.input<0 && bus.output.size()==splash_output_size,
                "Splash advanced before a key arrived");
        bus.input='E';
      }
      if (cpu.s_.pc==0xb406 && command) ++fms_calls;
      if (steps && cpu.s_.sp >= maze_begin && cpu.s_.sp < stack_floor)
        throw std::runtime_error("CPU stack overlapped W68 workspace");
      if(cpu.s_.pc==step) {
        if (steps == 0 && seed_text) {
          const auto seed = std::stoul(seed_text, nullptr, 0);
          for (unsigned i = 0; i < 4; ++i)
            bus.ram[seed_address + i] = uint8_t(seed >> (24 - 8 * i));
        }
        require(bus.ram[unitread] == 0x7f,
                "W68 code overwritten at UNITREAD after guest step "+std::to_string(steps)+
                " segment "+std::to_string(bus.ram[sid])+" pc="+std::to_string(val16(pc)));
        const unsigned s=bus.ram[sid], p=val16(pc);
        const unsigned depth=(val16(sp)-0x8800)/2;
        const unsigned op=bus.ram[(s==1?code1:s==11?flood_base:overlay)+p];
        const auto frame_depth = bus.ram[frames] + (val16(flood_sp) - flood_base) / 3;
        trace << ++steps << ',' << s << ',' << unsigned(bus.ram[proc]) << ','
              << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << p << ','
              << std::setw(2) << op << std::dec << ',' << frame_depth << ',' << depth << ',';
        if(depth) trace << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << val16(val16(sp)-2) << std::dec;
        trace << '\n';
      }
      const bool waiting = cpu.s_.pc==done || cpu.s_.pc==spell_wait || cpu.s_.pc==maze_help_wait;
      if (command && steps && cpu.s_.pc==0xad03) returning_to_flex=true;
      const bool flex_prompt = returning_to_flex && cpu.s_.pc==wait;
      if(command && steps>0 && (waiting || flex_prompt) && game_next==game_keys.size()) {
        if (test == "hgr-store") {
          const auto protected_code = sym("scenario_prepare");
          require(protected_code >= 0x2000 && protected_code + 40 <= 0x4000,
                  "Test code must overlap the Apple graphics page");
          const auto original = bus.ram[protected_code];
          bus.ram[sp] = 0x88;
          bus.ram[sp+1] = 0x06;
          bus.ram[0x8800] = protected_code >> 8;
          bus.ram[0x8801] = protected_code & 0xff;
          std::fill(bus.ram.begin()+0x8802,bus.ram.begin()+0x8806,0);
          cpu.s_.pc = sym("op_stb");
          for (unsigned n=0; n<20000 && cpu.s_.pc!=step; ++n) cpu.step();
          require(cpu.s_.pc==step,"HGR byte store did not return to VM");
          require(bus.ram[protected_code]==original,"HGR byte store overwrote W68 code");
          require(bus.output.find("[RESOURCE graphics.HGR dst=")!=std::string::npos,
                  "HGR byte store omitted resource marker");

          // Encounter portraits clear 22-byte runs on the Apple graphics page.
          const auto fill_start = uint16_t(protected_code + 18);
          const auto first = bus.ram.begin() + fill_start;
          const std::vector<uint8_t> code(first, first + 22);
          const auto output_start = bus.output.size();
          const auto fill_base = uint16_t(fill_start - 2);
          const uint8_t args[] = {uint8_t(fill_base >> 8), uint8_t(fill_base),
                                  0, 2, 0, 22, 0, 0};
          std::copy(std::begin(args), std::end(args), bus.ram.begin() + 0x8800);
          bus.ram[sp+1] = 8;
          cpu.s_.pc = sym("csp_fill");
          for (unsigned n=0; n<20000 && cpu.s_.pc!=step; ++n) cpu.step();
          require(cpu.s_.pc==step && val16(sp)==0x8800,"HGR fill did not return to VM");
          require(std::equal(code.begin(), code.end(), first),"HGR fill overwrote W68 code");
          require(bus.output.find("[RESOURCE graphics.HGR dst=",output_start)!=std::string::npos &&
                  bus.output.find(" bytes=0016]",output_start)!=std::string::npos,
                  "HGR fill omitted its 22-byte resource marker");
          std::cout << "W68 protected code from HGR byte stores and fills\n";
          return 0;
        }
        trace.close();
        std::ofstream(output_prefix+"-output.bin",std::ios::binary).write(bus.output.data(),bus.output.size());
        if (test == "explore" || test == "explore-ansi") {
          std::ofstream(output_prefix+"-disk.dsk",std::ios::binary).write(
              reinterpret_cast<const char *>(bus.disk.data()),bus.disk.size());
          std::ofstream(output_prefix+"-globals.bin",std::ios::binary).write(
              reinterpret_cast<const char *>(bus.ram.data()+sym("globals")),sym("global_size"));
          std::ofstream(output_prefix+"-preview.bin",std::ios::binary).write(
              reinterpret_cast<const char *>(bus.ram.data()+sym("text_preview")),41);
          if (flex_prompt) {
            require(bus.output.size() >= 3 &&
                    bus.output.compare(bus.output.size() - 3, 3, "+++") == 0,
                    "W68 did not return to a visible FLEX prompt");
            std::cout << "W68 returned to FLEX after " << steps << " guest steps\n";
            return 0;
          }
          std::cout << "W68 waiting after " << steps << " guest steps at "
                    << unsigned(bus.ram[sid]) << ':' << unsigned(bus.ram[proc])
                    << ':' << std::hex << std::uppercase << val16(pc) << std::dec;
          const auto caller = val16(sym("frame_ptr")) - 14;
          std::cout << " caller " << unsigned(bus.ram[caller]) << ':'
                    << unsigned(bus.ram[caller+1])
                    << " base=" << std::hex << val16(sym("base"))
                    << " next=" << val16(sym("frame_next"))
                    << " sp=" << val16(sym("vm_sp"))
                    << " screen=" << val16(sym("screen_pos")) << std::dec
                    << " cursor=" << unsigned(bus.ram[sym("cursor_x")]) << ','
                    << unsigned(bus.ram[sym("cursor_y")])
                    << " cpu=" << n << " fms=" << fms_calls << '\n';
          return 0;
        }
        if (test=="splash")
          require(splash_key_at && bus.input<0, "Splash key reached the Castle input");
        const unsigned expected_steps=test=="encounter" || test=="encounter-ansi"?77354:test=="ansi-stairs"?43490:test=="ansi-repeat"?46244:test=="forward" || test=="ansi"?44931:test=="dungeon"?43618:test=="fighter"?10560:test=="training"?658:castle?321:54;
        require(steps==expected_steps,"Unexpected guest step count "+std::to_string(steps));
        const std::string expected_text=test=="encounter-ansi"?"\x1b[9;1HCOMBAT":test=="encounter"?"[RESOURCE graphics.HGR dst=20A9 bytes=000A]":test=="ansi" || test=="ansi-repeat" || test=="ansi-stairs"?"\x1b[2J":(test=="dungeon" || test=="forward")?"L)EAVE THE CAMP.":test=="fighter"?"YOU MAY L)EAVE WHEN READY":test=="training"?"TRAINING GROUNDS":castle?"MARKET":" SCENARIO MASTER IN DRV 1, PRESS [RET]";
        require(bus.output.find(expected_text)!=std::string::npos,
                "Missing guest screen: "+bus.output);
        std::cout << "W68 reached " << test << " in " << steps << " steps\n";
        return 0;
      }
      if(command && steps>0 && (cpu.s_.pc==unsupported || cpu.s_.pc==failed)) {
        std::ofstream(output_prefix+"-output.bin",std::ios::binary).write(bus.output.data(),bus.output.size());
        throw std::runtime_error("Guest stopped after "+std::to_string(steps)+
            " instructions, segment "+std::to_string(bus.ram[sid])+" procedure "+
            std::to_string(bus.ram[proc])+" pc="+std::to_string(val16(pc)));
      }
      if(command && steps>0 && waiting && game_next<game_keys.size()) {
        bus.input=uint8_t(game_keys[game_next++]);
      }
      if(cpu.s_.pc==wait && bus.input<0) {
        if(next<keys.size()) bus.input=uint8_t(keys[next++]);
        else if(!command && bus.output.size()>=3 && bus.output.substr(bus.output.size()-3)=="+++") {
          keys=ansi?"1.W68A\r":castle?"1.W68C\r":"1.W68\r";next=0;command=true;
        }
      }
      try { cpu.step(); }
      catch (...) {
        std::cerr << "CPU=" << std::hex << cpu.s_.pc
                  << " seg=" << unsigned(bus.ram[sid])
                  << " proc=" << unsigned(bus.ram[proc])
                  << " attr=" << val16(sym("attr_ptr"))
                  << " base=" << val16(sym("base"))
                  << " next=" << val16(sym("frame_next"))
                  << " local=" << val16(sym("local_bytes"))
                  << " left=" << val16(sym("clear_left")) << std::dec << '\n';
        throw;
      }
    }
    throw std::runtime_error("Timed out at PC="+std::to_string(cpu.s_.pc)+
        " guest="+std::to_string(steps)+" block="+std::to_string(val16(sym("scenario_block")))+
        " dest="+std::to_string(val16(sym("load_dest")))+
        " left="+std::to_string(val16(sym("load_left"))));
  } catch(const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
