#include "parse_arguments.hpp"
#include "credential/credential.hpp"
#include "password/password_entropy.hpp"
#include "preset/preset.hpp"
#include <cmath>
#include <stdexcept>
#include <string>

#ifndef PASSWORD_GENERATOR_VERSION
#define PASSWORD_GENERATOR_VERSION "unknown"
#endif

ParseResult ParseArguments::parse_args(int argc, char* argv[], Settings& settings) {
    try {
        // Define command line options
        po::options_description desc("Allowed options");
        desc.add_options()
            ("help,h", "Show help message")
            ("version,v", "Show version information")
            ("mutate", po::value<std::string>(), "Generate mutations of a supplied password")
            ("fake-credentials", "Generate synthetic username, email, and password records")
            ("count", po::value<int>(&settings.num_passwords), "Number of synthetic credential records to generate")
            ("format", po::value<std::string>(&settings.credential_format), "Credential output format: csv or json")
            ("username-style", po::value<std::string>(&settings.username_style), "Username style: first.last, initiallast, firstlastnumber, or random")
            ("first-names-file", po::value<std::string>(&settings.first_names_file), "Path to a first-name wordlist")
            ("last-names-file", po::value<std::string>(&settings.last_names_file), "Path to a last-name wordlist")
            ("domains-file", po::value<std::string>(&settings.domains_file), "Path to an email-domain wordlist")
            ("domain", po::value<std::string>(&settings.credential_domain), "Use one email domain for synthetic credentials")
            ("length", po::value<size_t>(&settings.length), "Set desired password length (default: 12)")
            ("no-uppercase", "Disable uppercase requirement")
            ("no-lowercase", "Disable lowercase requirement")
            ("no-digits", "Disable digit requirement")
            ("no-special", "Disable special character requirement")
            ("no-color", "Disable colored output")
            ("quiet", "Print only generated passwords to standard output")
            ("save-only", "Save output without printing passwords to standard output")
            ("advanced", "Show detailed offline-attack estimates")
            ("age-days", po::value<double>(), "Add a compromise estimate for this many unchanged-password days")
            ("num-passwords", po::value<int>(&settings.num_passwords),"Number of passwords to generate (default: 1)")
            ("unique", "Ensure passwords in a batch are distinct")
            ("preset", po::value<std::string>(), "Use a preset: web, legacy, or pin")
            ("preset-file", po::value<std::string>(), "Load custom presets from an INI-style file")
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

        if (vm.count("mutate") && vm.count("honey-password")) {
            std::cerr << "Error: --mutate cannot be combined with --honey-password.\n";
            return ParseResult::error;
        }
        if (vm.count("fake-credentials") && vm.count("mutate")) {
            std::cerr << "Error: --fake-credentials cannot be combined with --mutate.\n";
            return ParseResult::error;
        }
        if (vm.count("fake-credentials") && vm.count("honey-password")) {
            std::cerr << "Error: --fake-credentials cannot be combined with --honey-password.\n";
            return ParseResult::error;
        }
        if (vm.count("count") && vm.count("num-passwords")) {
            std::cerr << "Error: Use either --count or --num-passwords, not both.\n";
            return ParseResult::error;
        }
        if (vm.count("domain") && vm.count("domains-file")) {
            std::cerr << "Error: Use either --domain or --domains-file, not both.\n";
            return ParseResult::error;
        }
        if (vm.count("mutate") && (vm.count("preset") || vm.count("preset-file"))) {
            std::cerr << "Error: --mutate cannot be combined with preset options.\n";
            return ParseResult::error;
        }

        if (vm.count("preset-file") && !vm.count("preset")) {
            std::cerr << "Error: --preset-file requires --preset.\n";
            return ParseResult::error;
        }
        if (vm.count("preset") && vm.count("honey-password")) {
            std::cerr << "Error: --preset is not supported with --honey-password.\n";
            return ParseResult::error;
        }

        std::optional<std::string> preset_file = std::nullopt;
        if (vm.count("preset-file")) {
            preset_file = vm["preset-file"].as<std::string>();
            if (preset_file->empty()) {
                std::cerr << "Error: Preset file path cannot be empty.\n";
                return ParseResult::error;
            }
        }
        if (vm.count("preset")) {
            const std::string preset_name = vm["preset"].as<std::string>();
            const preset::ApplyResult result = preset::apply(settings, preset_name, preset_file);
            if (!result.success) {
                std::cerr << "Error: " << result.error << '\n';
                return ParseResult::error;
            }
        }
        po::notify(vm);

        if (vm.count("blacklist") && (settings.blacklist.size() < 2 ||
            settings.blacklist.front() != '{' || settings.blacklist.back() != '}')) {
            std::cerr << "Error: --blacklist must be enclosed in braces.\n";
            return ParseResult::error;
        }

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
        if (vm.count("save-only")) {
            if (!vm.count("save-file") || settings.save_file.empty()) {
                std::cerr << "Error: --save-only requires --save-file.\n";
                return ParseResult::error;
            }
            settings.save_only = true;
        }

        if (vm.count("advanced")) {
            settings.advanced = true;
        }
        if (vm.count("age-days")) {
            settings.age_days = vm["age-days"].as<double>();
        }

        if (vm.count("mutate")) {
            settings.mutation_input = vm["mutate"].as<std::string>();
            if (settings.mutation_input->empty()) {
                std::cerr << "Error: The password supplied to --mutate cannot be empty.\n";
                return ParseResult::error;
            }
        }

        if (vm.count("fake-credentials")) {
            settings.fake_credentials = true;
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
            (vm.count("wordlist-file") && settings.wordlist_file.empty()) ||
            (vm.count("first-names-file") && settings.first_names_file.empty()) ||
            (vm.count("last-names-file") && settings.last_names_file.empty()) ||
            (vm.count("domains-file") && settings.domains_file.empty()) ||
            (vm.count("domain") && settings.credential_domain.empty())) {
            std::cerr << "Error: Input path or domain cannot be empty.\n";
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
                "blacklist-file", "guesses-per-second", "unique", "preset", "preset-file",
                "advanced", "age-days", "fake-credentials", "count", "format", "username-style",
                "first-names-file", "last-names-file", "domains-file", "domain"
            };
            for (const auto& option : unsupported_options) {
                if (vm.count(option)) {
                    std::cerr << "Error: --" << option
                              << " is not supported with --honey-password.\n";
                    return ParseResult::error;
                }
            }
        }

        if (settings.mutation_input.has_value()) {
            const std::vector<std::string> unsupported_options = {
                "length", "no-uppercase", "no-lowercase", "no-digits", "no-special",
                "custom-chars", "exclude-chars", "no-ambiguous", "blacklist",
                "blacklist-file", "wordlist-file", "min-entropy", "honey-password",
                "guesses-per-second", "preset", "preset-file", "advanced", "age-days",
                "fake-credentials", "count", "format", "username-style", "first-names-file",
                "last-names-file", "domains-file", "domain"
            };
            for (const auto& option : unsupported_options) {
                if (vm.count(option)) {
                    std::cerr << "Error: --" << option
                              << " is not supported with --mutate.\n";
                    return ParseResult::error;
                }
            }
        }

        const std::vector<std::string> credential_options = {
            "count", "format", "username-style", "first-names-file", "last-names-file",
            "domains-file", "domain"
        };
        if (!settings.fake_credentials) {
            for (const auto& option : credential_options) {
                if (vm.count(option)) {
                    std::cerr << "Error: --" << option << " requires --fake-credentials.\n";
                    return ParseResult::error;
                }
            }
        } else {
            const std::vector<std::string> unsupported_options = {
                "wordlist-file", "advanced", "age-days"
            };
            for (const auto& option : unsupported_options) {
                if (vm.count(option)) {
                    std::cerr << "Error: --" << option
                              << " is not supported with --fake-credentials.\n";
                    return ParseResult::error;
                }
            }
            if (!credential::is_supported_format(settings.credential_format)) {
                std::cerr << "Error: Credential format must be csv or json.\n";
                return ParseResult::error;
            }
            if (!credential::is_supported_username_style(settings.username_style)) {
                std::cerr << "Error: Unsupported username style. Choose first.last, initiallast, "
                          << "firstlastnumber, or random.\n";
                return ParseResult::error;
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
    if (settings.length > 4096) {
        std::cerr << "Error: Password length cannot exceed 4096.\n";
        return false;
    }

    if (settings.num_passwords < 1) {
        std::cerr << "Error: Number of passwords must be at least 1.\n";
        return false;
    }
    if (settings.num_passwords > 100000) {
        std::cerr << "Error: Number of passwords cannot exceed 100000.\n";
        return false;
    }

    if (settings.age_days.has_value() &&
        (!std::isfinite(settings.age_days.value()) || settings.age_days.value() < 0.0)) {
        std::cerr << "Error: Age in days must be non-negative.\n";
        return false;
    }
    if (settings.age_days.has_value() && !settings.advanced) {
        std::cerr << "Error: --age-days requires --advanced.\n";
        return false;
    }

    if (settings.mutation_input.has_value()) {
        return true;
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
    << "  --mutate PASSWORD       Generate mutations of a supplied password\n"
    << "  --fake-credentials      Generate synthetic credential records\n"
    << "  --count N               Number of synthetic credential records\n"
    << "  --format F              Credential format: csv or json\n"
    << "  --username-style S      first.last, initiallast, firstlastnumber, or random\n"
    << "  --first-names-file F    Path to a first-name wordlist\n"
    << "  --last-names-file F     Path to a last-name wordlist\n"
    << "  --domains-file F        Path to an email-domain wordlist\n"
    << "  --domain D              Use one email domain for synthetic credentials\n"
    << "  --no-uppercase          Disable uppercase requirement\n"
    << "  --no-lowercase          Disable lowercase requirement\n"
    << "  --no-digits             Disable digit requirement\n"
    << "  --no-color              Disable colored output\n"
    << "  --quiet                 Print only generated passwords to standard output\n"
    << "  --save-only             Save output without printing passwords\n"
    << "  --advanced              Show detailed offline-attack estimates\n"
    << "  --age-days N            Add an unchanged-password estimate in advanced mode\n"
    << "  --no-special            Disable special character requirement\n"
    << "  --num-passwords N       Number of passwords to generate (default: 1)\n"
    << "  --unique                Ensure passwords in a batch are distinct\n"
    << "  --preset NAME           Use a preset: web, legacy, or pin\n"
    << "  --preset-file F         Load custom presets from an INI-style file\n"
    << "  --seed N                Use deterministic seed for random generation\n"
    << "  --custom-chars S        Use a custom character pool\n"
    << "  --exclude-chars S       Exclude characters from the pool\n"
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
    << "Mutation mode supports --num-passwords, --unique, --seed, --quiet, --no-color,\n"
    << "and --save-file.\n\n"
    << "Synthetic credential mode supports normal password-policy options, presets, --unique,\n"
    << "--seed, and --save-file. It emits CSV or JSON with fictional fallback names and test domains.\n\n"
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
