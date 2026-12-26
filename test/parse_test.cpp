/*
 * Copyright (c) 2026 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

// Tests what picotool's command line parser makes of a command line. No command is run, and no device is looked for.

#define main picotool_main
#include "main.cpp"
#undef main

#include <random>

// The settings that are not at their default. Add new ones here.
static std::string describe(const _settings &s) {
    static const _settings d;
    std::ostringstream o;
    #define F(f) if (s.f != d.f) o << #f "=" << +s.f << ' ';
    #define T(f) if (s.f != d.f) o << #f "='" << s.f << "' ";
    #define V(f) if (s.f != d.f) { o << #f "=["; for (auto &x : s.f) o << x << ','; o << "] "; }
    for (size_t i = 0; i < sizeof(s.filenames) / sizeof(s.filenames[0]); i++) {
        if (!s.filenames[i].empty()) o << "file" << i << "='" << s.filenames[i] << "' ";
        if (!s.file_types[i].empty()) o << "type" << i << "='" << s.file_types[i] << "' ";
    }
    F(bus) F(address) F(vid) F(pid) T(ser) F(led) F(active_low) F(force_rp2040) F(target_debugprobe) F(offset) F(from) F(to)
    F(offset_set) F(range_set) F(reboot_usb) F(reboot_app_specified) F(reboot_diagnostic_partition) F(force) F(force_no_reboot)
    F(only_force) T(switch_cpu) F(family_id) F(quiet) F(verbose)
    if (s.model) o << "model=" << s.model->name() << ' ';
    F(otp.redundancy) F(otp.raw) F(otp.ecc) F(otp.ignore_set) F(otp.fuzzy) F(otp.value) F(otp.led_pin) F(otp.list_pages)
    F(otp.list_no_descriptions) F(otp.list_field_descriptions) V(otp.selectors) F(otp.row) V(otp.extra_files) F(otp.dump_pages)
    F(info.show_basic) F(info.all) F(info.show_metadata) F(info.show_pins) F(info.show_device) F(info.show_debug) F(info.show_build)
    T(config.group) T(config.key) T(config.value)
    F(load.verify) F(load.execute) F(load.no_overwrite) F(load.no_overwrite_force) F(load.update) F(load.ignore_pt) F(load.partition)
    F(seal.hash) F(seal.sign) F(seal.clear_sram) F(seal.pin_xip_sram) F(seal.no_squash) F(seal.major_version) F(seal.minor_version)
    F(seal.rollback_version) V(seal.rollback_rows)
    F(encrypt.embed) F(encrypt.otp_key_page_set) F(encrypt.fast_rosc) F(encrypt.use_mbedtls) F(encrypt.no_clear_sram) F(encrypt.otp_key_page)
    F(link.align) F(save.all) F(save.verify) F(version.semantic) T(version.version)
    F(partition.hash) F(partition.sign) F(partition.singleton) F(partition.no_btstack_flash_bank)
    F(uf2.abs_block) F(uf2.abs_block_loc) F(uf2.offset) F(uf2.offset_set) F(uf2.partition) F(uf2.partition_set)
    F(bdev.fs) F(bdev.recursive) F(bdev.partition_number) F(bdev.partition_id) T(bdev.partition_name) F(bdev.format)
    F(bdev.force_formattable) F(bdev.force_writeable)
    return o.str();
}
static std::string try_parse(const std::string &line) {
    std::vector<std::string> args{"picotool"};
    std::stringstream ss(line);
    for (std::string arg; ss >> arg;) args.push_back(arg);
    std::vector<char *> argv;
    for (auto &arg : args) argv.push_back(&arg[0]);
    settings = _settings();
    std::ostringstream out;
    auto cout_buf = std::cout.rdbuf(out.rdbuf());
    int rc = parse((int)argv.size(), argv.data());
    std::cout.rdbuf(cout_buf);
    if (!rc) {
        auto rcs = describe(settings);
        return rcs.substr(0, rcs.find_last_not_of(' ') + 1);
    }
    auto text = out.str();
    auto pos = text.find("ERROR:");
    return pos == string::npos ? "ERROR" : text.substr(pos, text.find('\n', pos) - pos);
}

struct test_case {
    const char *line;
    const char *expected;
};

// Each line is a command, then the parts that can be in any order. The ones that are not options stay in order among
// themselves.
static const test_case any_order[] = {
    {"info | -a | -l | x.uf2 -t bin",
     "file0='x.uf2' type0='bin' info.all=1 info.show_build=1"},
    {"config | -s k -99 | -g grp | x.elf",
     "file0='x.elf' config.group='grp' config.key='k' config.value='-99'"},
    {"version | -s | 2.0.0",
     "version.semantic=1 version.version='2.0.0'"},
    {"link | --quiet | --verbose | -p 100 | o.uf2 | a.uf2 | b.uf2 | c.uf2",
     "file0='o.uf2' file1='a.uf2' file2='b.uf2' file3='c.uf2' quiet=1 verbose=1 link.align=256"},
    {"partition create | --quiet | -o 10001000 | --family absolute | --singleton | --abs-block 11000000 | p.json | o.uf2",
     "file0='p.json' file1='o.uf2' offset=268439552 offset_set=1 family_id=3834380119 quiet=1 partition.singleton=1 uf2.abs_block=1 uf2.abs_block_loc=285212672"},
    {"uf2 convert | --quiet | -o 10001000 | --family rp2040 | --platform rp2040 | --abs-block 11000000 | i.bin | o.uf2",
     "file0='i.bin' file1='o.uf2' offset=268439552 offset_set=1 family_id=3834380118 quiet=1 model=RP2040 uf2.abs_block=1 uf2.abs_block_loc=285212672"},
    {"uf2 convert | --quiet | --abs-block | i.bin -t bin | o.uf2 -t uf2",
     "file0='i.bin' type0='bin' file1='o.uf2' type1='uf2' quiet=1 uf2.abs_block=1"},
    {"uf2 combine | --quiet | --family rp2040 | --offset 1000 | --partition 1 | --abs-block | a.uf2 | b.uf2 | o.uf2",
     "file0='o.uf2' file1='a.uf2' file2='b.uf2' family_id=3834380118 quiet=1 uf2.abs_block=1 uf2.offset=4096 uf2.offset_set=1 uf2.partition=1 uf2.partition_set=1"},
    {"coprodis | --quiet | --verbose | a.dis | b.dis",
     "file0='a.dis' file1='b.dis' quiet=1 verbose=1"},
    {"otp list | -p | -n | -f | -i x.json | SEL1 | SEL2",
     "otp.list_pages=1 otp.list_no_descriptions=1 otp.list_field_descriptions=1 otp.selectors=[SEL1,SEL2,] otp.extra_files=[x.json,]"},
#if HAS_LIBUSB
    {"info | -b | -p | --debug | --ser S | --bus 1 | -f",
     "bus=1 ser='S' force=1 info.show_basic=1 info.show_pins=1 info.show_debug=1"},
    {"config | -s k v | -g grp | --ser S | --bus 1 | -f",
     "bus=1 ser='S' force=1 config.group='grp' config.key='k' config.value='v'"},
    {"load | -v | -x | --family rp2040 | -p 1 | -o 10001000 | --ser S | x.bin -t bin",
     "file0='x.bin' type0='bin' ser='S' offset=268439552 offset_set=1 family_id=3834380118 load.verify=1 load.execute=1 load.partition=1"},
    {"save | -r 10000000 10001000 | -v | --family rp2040 | --ser S | --bus 1 | x.uf2",
     "file0='x.uf2' bus=1 ser='S' from=268435456 to=268439552 range_set=1 family_id=3834380118 save.verify=1"},
    {"save | -a | -v | --ser S | --bus 1 | -f | x.bin",
     "file0='x.bin' bus=1 ser='S' force=1 save.all=1 save.verify=1"},
    {"save | -p | -v | --ser S | --bus 1 | -f | x.bin",
     "file0='x.bin' bus=1 ser='S' force=1 save.verify=1"},
    {"verify | -r 10000000 10001000 | -o 10002000 | --ser S | --bus 1 | -f | x.bin",
     "file0='x.bin' bus=1 ser='S' offset=268443648 from=268435456 to=268439552 offset_set=1 range_set=1 force=1"},
    {"erase | -r 10000000 10001000 | --ser S | --bus 1 | -f",
     "bus=1 ser='S' from=268435456 to=268439552 range_set=1 force=1"},
    {"erase | -p 1 | --ser S | --bus 1 | -f",
     "bus=1 ser='S' force=1 load.partition=1"},
    {"erase | -a | --ser S | --bus 1 | -f",
     "bus=1 ser='S' force=1"},
    {"reboot | -u | -g 1 | -c arm | --ser S | --bus 1 | -f",
     "bus=1 ser='S' reboot_usb=1 reboot_diagnostic_partition=1 force=1 switch_cpu='arm'"},
    {"partition info | -m rp2040 | --ser S | --bus 1 | -f",
     "bus=1 ser='S' force=1 family_id=3834380118"},
    {"uf2 info | --ser S | --bus 1 | -f",
     "bus=1 ser='S' force=1"},
    {"otp get | -c 3 | -r | -n | -z | --ser S | --bus 1 | 0x200 | 0x201",
     "bus=1 ser='S' otp.redundancy=3 otp.raw=1 otp.fuzzy=1 otp.list_no_descriptions=1 otp.selectors=[0x200,0x201,]"},
    {"otp get | -e | -i x.json | -z | --ser S | --bus 1 | -f | 0x200",
     "bus=1 ser='S' force=1 otp.ecc=1 otp.fuzzy=1 otp.selectors=[0x200,] otp.extra_files=[x.json,]"},
    {"otp set | -c 3 | -r | -s | -z | --ser S | --bus 1 | 0x200 | 0x12",
     "bus=1 ser='S' otp.redundancy=3 otp.raw=1 otp.ignore_set=1 otp.fuzzy=1 otp.value=18 otp.selectors=[0x200,]"},
    {"otp set | -e | -i x.json | --ser S | --bus 1 | -f | 0x200 | 0x12",
     "bus=1 ser='S' force=1 otp.ecc=1 otp.value=18 otp.selectors=[0x200,] otp.extra_files=[x.json,]"},
    {"otp load | -e | -s 0x240 | -i x.json | --ser S | --bus 1 | -f | x.bin -t bin",
     "file0='x.bin' type0='bin' bus=1 ser='S' force=1 otp.ecc=1 otp.row=576 otp.extra_files=[x.json,]"},
    {"otp dump | -e | -p | --output o.bin | --ser S | --bus 1 | -f",
     "file1='o.bin' bus=1 ser='S' force=1 otp.ecc=1 otp.dump_pages=1"},
    {"otp dump | -r | -p | --output o.bin | i.json",
     "file0='i.json' file1='o.bin' otp.raw=1 otp.dump_pages=1"},
    {"otp permissions | --led 5 | --hash | --sign | --ser S | --bus 1 | p.json | k.pem",
     "file0='p.json' file2='k.pem' bus=1 ser='S' otp.led_pin=5 seal.hash=1 seal.sign=1"},
    {"otp white-label | -s 0x280 | --ser S | --bus 1 | -f | w.json",
     "file0='w.json' bus=1 ser='S' force=1 otp.row=640"},
    {"bdev ls | -r | -p 1 | --filesystem fatfs | --format | --ser S | --bus 1 | dir",
     "file0='dir' bus=1 ser='S' bdev.fs=2 bdev.recursive=1 bdev.partition_number=1 bdev.format=1"},
    {"bdev cp | --partition-id 5 | --force-writeable | --partition-name N | --ser S | --bus 1 | a | :b",
     "file0='a' file1=':b' bus=1 ser='S' bdev.partition_id=5 bdev.partition_name='N' bdev.force_writeable=1"},
    {"bdev format | -p 1 | --filesystem littlefs | --force-formattable | --ser S | --bus 1",
     "bus=1 ser='S' bdev.fs=1 bdev.partition_number=1 bdev.force_formattable=1"},
#endif
#if HAS_MBEDTLS
    {"seal | --quiet | --hash | --sign | --major 1 | --rollback 2 | in.elf | out.elf | key.pem",
     "file0='in.elf' file1='out.elf' file2='key.pem' quiet=1 seal.hash=1 seal.sign=1 seal.major_version=1 seal.rollback_version=2"},
    {"seal | --quiet | --minor 1 | --rollback 2 100 200 | in.elf | out.elf",
     "file0='in.elf' file1='out.elf' quiet=1 seal.minor_version=1 seal.rollback_version=2 seal.rollback_rows=[256,512,]"},
    {"encrypt | --embed | --sign | --otp-key-page 5 | -o 10001000 | in.bin | out.elf | aes | iv",
     "file0='in.bin' file1='out.elf' file2='aes' file3='iv' offset=268439552 offset_set=1 seal.sign=1 encrypt.embed=1 encrypt.otp_key_page_set=1 encrypt.otp_key_page=5"},
    {"partition create | --quiet | --abs-block | --sign k.pem | p.json | o.uf2 | b.elf",
     "file0='p.json' file1='o.uf2' file2='b.elf' file3='k.pem' quiet=1 uf2.abs_block=1"},
#endif
};

static const test_case exact[] = {
    // an option for a file goes to the file before it
    {"uf2 convert in.bin out.uf2 --quiet -t uf2", "file0='in.bin' file1='out.uf2' type1='uf2' quiet=1"},
    {"uf2 convert in.bin --quiet -t bin out.uf2", "file0='in.bin' type0='bin' file1='out.uf2' quiet=1"},
    // an optional value of an option is only that if it is valid
    {"uf2 convert --abs-block in.bin out.uf2", "file0='in.bin' file1='out.uf2' uf2.abs_block=1"},
    {"uf2 convert in.bin out.uf2 --abs-block zz", "ERROR: zz is not a valid hex value"},
    {"uf2 convert in.bin out.uf2 11000000", "ERROR: unexpected argument: 11000000"},
    // what an option needs can look like an option
    {"config -s key -99", "config.key='key' config.value='-99'"},
    {"config -s key --value", "config.key='key' config.value='--value'"},
    {"config -s key", "ERROR: missing <value>"},
    {"info --all --nonsense", "ERROR: unexpected option: --nonsense"},
    {"info a.uf2 b.uf2", "ERROR: unexpected argument: b.uf2"},
#if HAS_LIBUSB
    {"info a.uf2 --ser S", "ERROR: unexpected option: --ser"},
    {"info --ser S a.uf2", "ERROR: unexpected argument: a.uf2"},
    {"info --bus", "ERROR: missing bus number"},
    {"info --bus 256", "ERROR: <bus> must be <= 255"},
    {"reboot -g -3 -u", "reboot_usb=1 reboot_diagnostic_partition=-3"},
    {"load", "ERROR: missing <filename>"},
    {"load -v", "ERROR: missing <filename>"},
    {"otp set", "ERROR: missing <selector>"},
    {"load --nonsense", "ERROR: unexpected option: --nonsense"},
    {"save -a -p a.uf2", "ERROR: unexpected option: -p"},
    {"save -r 10000000 a.uf2", "ERROR: Garbage after hex value: .uf2"},
    {"otp get -c 0 0x200", "ERROR: <copies> must be >= 1"},
    {"otp get 0x200 --nonsense", "ERROR: unexpected option: --nonsense"},
    {"otp set 0x200", "ERROR: missing <value>"},
    {"otp set 0x200 value", "ERROR: value is not a valid integer"},
    {"otp set 0x200 1 2", "ERROR: unexpected argument: 2"},
#endif
};

static int failures = 0;

static void check(const std::string &line, const std::string &expected) {
    auto actual = try_parse(line);
    if (actual == expected) return;
    if (failures++ < 20) {
        std::cout << "picotool " << line << "\n  expected: " << expected << "\n  actual:   " << actual << "\n";
    }
}

static void check_any_order(const test_case &test, int num_orders) {
    std::vector<std::string> options, values;
    std::stringstream ss(test.line);
    std::string command, part;
    std::getline(ss, command, '|');
    while (std::getline(ss, part, '|')) {
        part = part.substr(part.find_first_not_of(' '));
        (part[0] == '-' ? options : values).push_back(part);
    }
    auto line_for = [&](const std::vector<bool> &is_value) {
        auto line = command;
        size_t option = 0, value = 0;
        for (bool v : is_value) line += (v ? values[value++] : options[option++]) + " ";
        return line;
    };
    std::vector<bool> is_value(options.size() + values.size());
    std::fill(is_value.begin() + options.size(), is_value.end(), true);
    check(line_for(is_value), test.expected);
    std::mt19937 rand(1);
    for (int i = 0; i < num_orders; i++) {
        std::shuffle(options.begin(), options.end(), rand);
        std::shuffle(is_value.begin(), is_value.end(), rand);
        check(line_for(is_value), test.expected);
    }
}

int main() {
    for (const auto &test : any_order) check_any_order(test, 100);
    for (const auto &test : exact) check(test.line, test.expected);
    if (failures) {
        std::cout << failures << " command lines were not parsed as expected\n";
        return 1;
    }
    std::cout << "All command lines were parsed as expected\n";
    return 0;
}
