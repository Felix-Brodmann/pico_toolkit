/**
 * @file error.hpp
 * @brief Defines the Error struct for representing error messages.
 * @author Felix Brodmann
 * @date 2026-04-27
 * @version 1.0.0
 */

#pragma once

#include <string>

/**
 * @struct Error
 * @brief Represents an error encapsulated as a string message.
 * @ingroup pico_core
 */
struct Error
{
    /**
     * @brief The error message describing the error.
     */
    std::string message;

    ~Error() = default;
    explicit Error(std::string msg) : message(std::move(msg))
    {
    }
};