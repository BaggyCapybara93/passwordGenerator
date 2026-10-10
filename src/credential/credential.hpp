#pragma once

#include <string>
#include <vector>

#include "file_manager/file_manager.hpp"
#include "random.hpp"
#include "settings.hpp"

namespace credential {

struct WordLists {
    std::vector<std::string> first_names;
    std::vector<std::string> last_names;
    std::vector<std::string> domains;
};

struct Record {
    std::string username;
    std::string email;
    std::string password;
};

bool is_supported_format(const std::string& format);
bool is_supported_username_style(const std::string& style);
WordLists load_word_lists(const Settings& settings, file_manager& file_manager);
Record generate_record(const WordLists& word_lists, const Settings& settings, RNG& rng,
                       const std::string& password);
std::string format_records(const std::vector<Record>& records, const std::string& format);

} // namespace credential
