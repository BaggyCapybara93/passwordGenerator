#pragma once
#include <mutex>
#include <optional>
#include <unordered_set>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <random.hpp>
#include <settings.hpp>
#include "file_manager/file_manager.hpp"

class Password_Generator{
    private:
        std::shared_ptr<Settings> settings_;
        std::shared_ptr<RNG> rng_; 

        std::shared_ptr<std::unordered_set<std::string>> blacklist_;
        std::shared_ptr<file_manager> file_manager_;
        std::vector<std::string> generated_passwords_;
        double search_space_entropy_ = 0.0;
        std::string effective_pool_;

        /**
         * @brief Generate a password
         * @return A string of the password generated
         */
        std::string generate_password();

        /**
         * @brief Generate multiple passwords and display them
         * @param num_passwords Number of passwords to generate
         */
        void generate_passwords(int num_passwords);

        /** Generate mutated variants of a supplied password and display them. */
        void generate_mutations(int num_passwords);

        /** Generate structured synthetic username, email, and password records. */
        void generate_credentials(int num_passwords);

        /**
         * @brief Generate and display a single password
         * @param password The password to display
         */
        void display_password(const std::string& password);

        /**
         * @brief Save generated passwords to file
         */
        void save_passwords_to_file();

    public:
        Password_Generator(std::shared_ptr<Settings> settings, std::shared_ptr<RNG> rng)
            : settings_(settings), rng_(rng), file_manager_(std::make_shared<file_manager>()) {}

        /**
         * @brief Starts the password_generator
         */
        void initialize();
};
