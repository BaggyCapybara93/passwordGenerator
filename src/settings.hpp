#pragma once

#include <string>
#include <optional>
#include <cstdint>

struct Settings {
    size_t length = 12;
    std::optional<uint64_t> seed = std::nullopt;
    std::optional<std::string> mutation_input = std::nullopt;
    bool fake_credentials = false;
    std::string credential_format = "csv";
    std::string username_style = "first.last";
    std::string first_names_file = "";
    std::string last_names_file = "";
    std::string domains_file = "";
    std::string credential_domain = "";
    int num_passwords = 1;
    bool unique = false;                   // Ensure generated passwords are distinct within a batch
    bool req_uppercase = true;
    bool req_lowercase = true;
    bool req_digits = true;
    bool req_special = true;
    bool no_color = false;
    bool quiet = false;                    // Print only generated passwords to stdout
    bool save_only = false;
    bool advanced = false;                 // Display detailed offline-attack estimates
    std::optional<double> age_days = std::nullopt;
    std::string custom_chars = "";           // Custom character pool
    std::string exclude_chars = "";          // Characters to exclude from default pools
    std::string blacklist = "";              // Comma-separated list of passwords to blacklist (e.g., "{pass1,pass2,pass3}")
    std::string blacklist_file = "";         // Path to blacklist file
    std::string wordlist_file = "";          // Path to word list file for honey passwords
    bool exclude_ambiguous = false;          // Exclude ambiguous characters (0/O, 1/l/I)
    double min_entropy = 0.0;                // Minimum entropy threshold in bits (default: 0 means no minimum)
    bool is_honeypassword = false;
    double guesses_per_second = 1e9;
    std::string save_file = "";              // Path to save generated passwords
    
    //Allow editing of these in the future 
    const std::string uppercase_string = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    const std::string lowercase_string = "abcdefghijklmnopqrstuvwxyz";
    const std::string digits_string = "0123456789";
    const std::string special_string = "!@#$%^&*()_+~`|}{[]:;?><,./-=";
    const std::string ambiguous_chars = "0O1lI";
    
    // Default file paths
    const std::string default_blacklist_file = "blacklist.txt";
    const std::string default_wordlist_file = "wordlist.txt";
    const std::string default_save_file = "saved_passwords.txt";
};
