#include "credential/credential.hpp"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

namespace {
std::string trim(std::string value) {
    const auto not_space = [](unsigned char character) { return !std::isspace(character); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());
    return value;
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

std::string username_fragment(const std::string& word) {
    std::string result;
    for (const char character : word) {
        const unsigned char byte = static_cast<unsigned char>(character);
        if (std::isalnum(byte)) result += static_cast<char>(std::tolower(byte));
    }
    return result;
}

std::vector<std::string> load_name_list(file_manager& file_manager, const std::string& path,
                                        const std::vector<std::string>& fallback,
                                        const std::string& label) {
    if (path.empty()) return fallback;

    std::vector<std::string> values;
    std::unordered_set<std::string> seen;
    for (const std::string& line : file_manager.load_lines(path)) {
        const std::string value = username_fragment(trim(line));
        if (!value.empty() && seen.emplace(value).second) values.push_back(value);
    }
    if (values.empty()) {
        throw std::runtime_error(label + " wordlist contains no usable entries: " + path);
    }
    return values;
}

std::vector<std::string> load_domain_list(file_manager& file_manager, const Settings& settings) {
    if (!settings.credential_domain.empty()) return {lowercase(trim(settings.credential_domain))};
    if (settings.domains_file.empty()) return {"example.test", "lab.test"};

    std::vector<std::string> values;
    std::unordered_set<std::string> seen;
    for (const std::string& line : file_manager.load_lines(settings.domains_file)) {
        const std::string value = lowercase(trim(line));
        if (value.empty() || value.find_first_of(" \t") != std::string::npos) continue;
        if (seen.emplace(value).second) values.push_back(value);
    }
    if (values.empty()) {
        throw std::runtime_error("Domain wordlist contains no usable entries: " + settings.domains_file);
    }
    return values;
}

std::string select(const std::vector<std::string>& values, RNG& rng) {
    return values[rng.random_index(values.size())];
}

std::string csv_escape(const std::string& value) {
    if (value.find_first_of(",\"\n\r") == std::string::npos) return value;
    std::string result = "\"";
    for (const char character : value) {
        if (character == '\"') result += "\"\"";
        else result += character;
    }
    return result + "\"";
}

std::string json_escape(const std::string& value) {
    std::string result;
    for (const char character : value) {
        switch (character) {
            case '\"': result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default: result += character; break;
        }
    }
    return result;
}
} // namespace

namespace credential {

bool is_supported_format(const std::string& format) {
    return lowercase(format) == "csv" || lowercase(format) == "json";
}

bool is_supported_username_style(const std::string& style) {
    const std::string normalized = lowercase(style);
    return normalized == "first.last" || normalized == "initiallast" ||
           normalized == "firstlastnumber" || normalized == "random";
}

WordLists load_word_lists(const Settings& settings, file_manager& file_manager) {
    static const std::vector<std::string> fallback_first_names = {
        "mira", "soren", "lena", "kellan", "nora", "darian", "tessa", "orion"
    };
    static const std::vector<std::string> fallback_last_names = {
        "holloway", "vale", "frost", "merrow", "thorne", "calder", "wren", "ashford"
    };
    return {
        load_name_list(file_manager, settings.first_names_file, fallback_first_names, "First-name"),
        load_name_list(file_manager, settings.last_names_file, fallback_last_names, "Last-name"),
        load_domain_list(file_manager, settings)
    };
}

Record generate_record(const WordLists& word_lists, const Settings& settings, RNG& rng,
                       const std::string& password) {
    const std::string first_name = select(word_lists.first_names, rng);
    const std::string last_name = select(word_lists.last_names, rng);
    const std::string style = lowercase(settings.username_style);
    std::string username;
    if (style == "first.last") {
        username = first_name + "." + last_name;
    } else if (style == "initiallast") {
        username = first_name.substr(0, 1) + last_name;
    } else if (style == "firstlastnumber") {
        std::ostringstream number;
        number << std::setw(3) << std::setfill('0') << rng.random_index(1000);
        username = first_name + last_name + number.str();
    } else {
        username = first_name + "_" + last_name + std::to_string(rng.random_index(100000));
    }

    const std::string domain = select(word_lists.domains, rng);
    return {username, username + "@" + domain, password};
}

std::string format_records(const std::vector<Record>& records, const std::string& format) {
    std::ostringstream output;
    if (lowercase(format) == "csv") {
        output << "username,email,password";
        for (const Record& record : records) {
            output << '\n' << csv_escape(record.username) << ',' << csv_escape(record.email) << ','
                   << csv_escape(record.password);
        }
        return output.str();
    }

    output << "[\n";
    for (size_t index = 0; index < records.size(); ++index) {
        const Record& record = records[index];
        output << "  {\"username\": \"" << json_escape(record.username)
               << "\", \"email\": \"" << json_escape(record.email)
               << "\", \"password\": \"" << json_escape(record.password) << "\"}";
        if (index + 1 < records.size()) output << ',';
        output << '\n';
    }
    output << ']';
    return output.str();
}

} // namespace credential
