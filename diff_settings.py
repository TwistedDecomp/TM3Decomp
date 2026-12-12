def apply(config, args):
    config["arch"] = "mipsel"
    config["baseimg"] = "SCUS_942.49"
    config["myimg"] = "build/scus_942.49"
    config["mapfile"] = "build/scus_942.49.map"
    config["source_directories"] = ["src", "asm"]
    config["objdump_executable"] = "mipsel-linux-gnu-objdump"
    config["expected_dir"] = "expected/"
    config["map_format"] = "gnu"
    config["build_command"] = ["make", "--no-print-directory", "-j4"]
    config["makeflags"] = []
