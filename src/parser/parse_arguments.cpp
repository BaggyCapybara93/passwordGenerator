#include "parse_arguments.hpp"
#include "password/password_entropy.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <stdexcept>
#include <string>

#ifndef PASSWORD_GENERATOR_VERSION
#define PASSWORD_GENERATOR_VERSION "unknown"
#endif

namespace {
bool apply_preset(Settings& settings, std::string preset_name) {
    std::transform(preset_name.begin(), preset_name.end(), preset_name.begin(),
                   [](unsigned char character) {
                       return static_cast<char>(std::tolower(character));
                   });

    if (preset_name == "web") {
        settings.length = 16;
        settings.req_uppercase = true;
        settings.req_lowercase = true;
        settings.req_digits = true;
        settings.req_special = true;
        settings.custom_chars.clear();
        settings.exclude_chars.clear();
        settings.exclude_ambiguous = false;
        return true;
    }

    if (preset_name == "legacy") {
        settings.length = 12;
        settings.req_uppercase = true;
        settings.req_lowercase = true;
        settings.req_digits = true;
        settings.req_special = false;
        settings.custom_chars.clear();
        settings.exclude_chars.clear();
        settings.exclude_ambiguous = false;
        return true;
    }

    if (preset_name == "pin") {
        settings.length = 6;
        settings.req_uppercase = false;
        settings.req_lowercase = false;
        settings.req_digits = false;
        settings.req_special = false;
        settings.custom_chars = settings.digits_string;
        settings.exclude_chars.clear();
        settings.exclude_ambiguous = false;
        return true;
    }

    return false;
}
} // namespace

ParseResult ParseArguments::parse_args(int argc, char* argv[], Settings& settings) {
    try {
        // Define command line options
        po::options_description desc("Allowed options");
        desc.add_options()
            ("help,h", "Show help message")
            ("version,v", "Show version information")
            ("length", po::value<size_t>(&settings.length), "Set desired password length (default: 12)")
            ("no-uppercase", "Disable uppercase requirement")
            ("no-lowercase", "Disable lowercase requirement")
            ("no-digits", "Disable digit requirement")
            ("no-special", "Disable special character requirement")
            ("no-color", "Disable colored output")
            ("quiet", "Print only generated passwords to standard output")
            ("num-passwords", po::value<int>(&settings.num_passwords),"Number of passwords to generate (default: 1)")
            ("unique", "Ensure passwords in a batch are distinct")
            ("preset", po::value<std::string>(), "Use a preset: web, legacy, or pin")
            ("seed", po::value<uint64_t>(), "Use deterministic seed for random number generation")
            ("custom-chars", po::value<std::string>(&settings.custom_chars), "Custom character pool (e.g., \"abcXYZ123!@#\")")
            ("exclude-chars", po::value<std::string>(&settings.exclude_chars), "Characters to exclude from default pools (e.g., \"!@#$\")")
            ("blacklist", po::value<std::string>(&settings.blacklist), "Comma-separated list of passwords to blacklist (e.g., \"{pass1,pass2,pass3}\")")
            ("blacklist-file", po::value<std::string>(&settings.blacklist_file), "Path to blacklist file")
            ("wordlist-file", po::value<std::string>(&settings.wordlist_file), "Path to word list file for honey passwords")
            ("min-entropy", po::value<double>(&settings.min_entropy), "Set minimum entropy threshold in bits (default: 0 means no minimum)")
            ("no-ambiguous", "Exclude ambiguous characters (0/O, 1/l/I)")
            ("honey-password", "Generate a weak password designed to be compromised")
            ("guesses-per-second", po::value<double>(&settings.guesses_per_second), "Set brute-force guesses per second (default: 1e9)")
            ("save-file", po::value<std::string>(&settings.save_file), "Create a new private file for generated passwords (refuses existing files)");

        // Parse command line arguments
        po::variables_map vm;
        po::store(po::command_line_parser(argc, argv).options(desc).run(), vm);

        if (vm.count("help")) {
            print_help();
            return ParseResult::help;
        }
        if (vm.count("version")) {
            print_version();
            return ParseResult::version;
        }

        if (vm.count("preset")) {
            const std::string preset_name = vm["preset"].as<std::string>();
            if (!apply_preset(settings, preset_name)) {
                std::cerr << "Error: Unknown preset '" << preset_name
                          << "'. Supported presets are web, legacy, and pin.\n";
                return ParseResult::error;
            }
        }
        po::notify(vm);

        // Handle seed option
        if (vm.count("seed")) {
            settings.seed = vm["seed"].as<uint64_t>();
        }

        // Handle no-color option
        if (vm.count("no-color")) {
            settings.no_color = true;
        }

        if (vm.count("quiet")) {
            settings.quiet = true;
        }

        if (vm.count("unique")) {
            settings.unique = true;
        }

        if (vm.count("no-ambiguous")) {
            settings.exclude_ambiguous = true;
        }

        if(vm.count(("honey-password"))) {
            settings.is_honeypassword = true;
        }

        if ((vm.count("blacklist-file") && settings.blacklist_file.empty()) ||
            (vm.count("wordlist-file") && settings.wordlist_file.empty())) {
            std::cerr << "Error: Input file path cannot be empty.\n";
            return ParseResult::error;
        }
        if (vm.count("wordlist-file") && !settings.is_honeypassword) {
            std::cerr << "Error: --wordlist-file requires --honey-password.\n";
            return ParseResult::error;
        }

        // Handle character-type disable flags
        if (vm.count("no-uppercase")) {
            settings.req_uppercase = false;
        }
        if (vm.count("no-lowercase")) {
            settings.req_lowercase = false;
        }
        if (vm.count("no-digits")) {
            settings.req_digits = false;
        }
        if (vm.count("no-special")) {
            settings.req_special = false;
        }

        if (settings.is_honeypassword) {
            const std::vector<std::string> unsupported_options = {
                "no-uppercase", "no-lowercase", "no-digits", "no-special",
                "custom-chars", "exclude-chars", "no-ambiguous", "blacklist",
                "blacklist-file", "guesses-per-second", "unique", "preset"
            };
            for (const auto& option : unsupported_options) {
                if (vm.count(option)) {
                    std::cerr << "Error: --" << option
                              << " is not supported with --honey-password.\n";
                    return ParseResult::error;
                }
            }
        }

        // Validate settings
        if (!validate_settings(settings)) {
            return ParseResult::error;
        }

        return ParseResult::success;

    } catch (const po::error& e) {
        std::cerr << "Error parsing arguments: " << e.what() << "\n";
        return ParseResult::error;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
        return ParseResult::error;
    }
}

bool ParseArguments::validate_settings(Settings& settings) {
    // Validate basic settings
    if (settings.length < 1) {
        std::cerr << "Error: Password length must be at least 1.\n";
        return false;
    }

    if (settings.num_passwords < 1) {
        std::cerr << "Error: Number of passwords must be at least 1.\n";
        return false;
    }

    if (!std::isfinite(settings.min_entropy) || settings.min_entropy < 0) {
        std::cerr << "Error: Minimum entropy must be non-negative.\n";
        return false;
    }

    if (settings.is_honeypassword && settings.min_entropy > 0) {
        std::cerr << "Error: A honey password cannot be generated with a minimum entropy requirement.\n";
        return false;
    }

    // Honey passwords are generated from words and predictable suffixes, so the
    // normal character-pool requirements do not apply.
    if (settings.is_honeypassword) {
        return true;
    }

    if (!std::isfinite(settings.guesses_per_second) || settings.guesses_per_second <= 0) {
        std::cerr << "Error: Guesses per second must be positive.\n";
        return false;
    }

    const std::string effective_pool = build_effective_character_pool(settings);
    if (effective_pool.empty()) {
        std::cerr << "Error: No characters available for password generation.\n";
        return false;
    }
    if (!has_valid_output_space(settings)) {
        std::cerr << "Error: The selected length and character pool cannot satisfy the enabled character requirements.\n";
        return false;
    }

    if (settings.min_entropy > 0 && settings.min_entropy > 1024) {
        std::cerr << "Error: Minimum entropy must be between 0 and 1024 bits.\n";
        return false;
    }
    
    return true;
}

void ParseArguments::print_help() {
    std::cout << "Usage: " << std::string(program_name) << " [options]\n\n"
    << "Generate random passwords with customizable options.\n\n"
    << "Options:\n"
    << "  --length N              Set desired password length (default: 12)\n"
    << "  --no-uppercase          Disable uppercase requirement\n"
    << "  --no-lowercase          Disable lowercase requirement\n"
    << "  --no-digits             Disable digit requirement\n"
    << "  --no-color              Disable colored output\n"
    << "  --quiet                 Print only generated passwords to standard output\n"
    << "  --no-special            Disable special character requirement\n"
    << "  --num-passwords N       Number of passwords to generate (default: 1)\n"
    << "  --unique                Ensure passwords in a batch are distinct\n"
    << "  --preset NAME           Use a preset: web, legacy, or pin\n"
    << "  --seed N                Use deterministic seed for random generation\n"
    << "  --blacklist S           Comma-separated list of passwords to blacklist (e.g., \"{pass1,pass2,pass3}\")\n"
    << "  --blacklist-file F      Path to blacklist file\n"
    << "  --wordlist-file F       Path to word list file for honey passwords\n"
    << "  --min-entropy N         Set minimum entropy threshold in bits (default: 0 means no minimum)\n"
    << "  --no-ambiguous          Exclude ambiguous characters (0/O, 1/l/I)\n"
    << "  --honey-password        Generate a weak password designed to be compromised\n"
    << "  --guesses-per-second N  Set brute-force guesses per second (default: 1e9)\n"
    << "  --save-file F           Create a private password file (refuses existing files)\n"
    << "  --help, -h              Show this help message and exit\n"
    << "  --version, -v           Show version information and exit\n\n"
    << "Honey-password mode supports --length, --num-passwords, --seed, --wordlist-file,\n"
    << "--quiet, --no-color, and --save-file.\n\n"
    << "Presets establish defaults; explicitly supplied options override them.\n\n"
    << "Example:\n"
    << "  " << program_name << " --length 32 --no-special --num-passwords 5\n"
    << "  " << program_name << " --length 16 --custom-chars \"abcXYZ123!@#\"\n"
    << "  " << program_name << " --length 16 --exclude-chars \"!@#$\"\n"
    << "  " << program_name << " --length 12 --blacklist \"{weak123,default,password}\"\n"
    << "  " << program_name << " --length 16 --no-ambiguous\n"
    << "  " << program_name << " --guesses-per-second 1e8\n";
}

void ParseArguments::print_version() {
    std::cout << program_name << ' ' << PASSWORD_GENERATOR_VERSION << '\n';
}
