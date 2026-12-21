/* -*- Mode: c++; c-basic-offset: 4; tab-width: 4; coding: utf-8; -*-  */
/*
 * Copyright (C) 2024 RPf 
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <functional>
#include <source_location>
#include <memory>
#include <glibmm.h>
#include <unordered_map>
#include <giomm-2.4/giomm.h>

#include "StringUtils.hpp"
#include "psc_format.hpp"

#include <unordered_set>

namespace psc {
namespace log {


enum class Type {
    Default,
    File,
    Console,
    None
};

enum class Level
{
    // see gd_errors.h or syslog.h
      Severe = 0
    , Alert
    , Crit
    , Error
    , Warn
    , Notice
    , Info
    , Debug
};

constexpr std::initializer_list<Level> all_Levels = {
      Level::Severe
    , Level::Alert
    , Level::Crit
    , Level::Error
    , Level::Warn
    , Level::Notice
    , Level::Info
    , Level::Debug
};


class LogPlugin
{
public:
    LogPlugin(const char* prefix);
    explicit LogPlugin(const LogPlugin& orig) = delete;
    virtual ~LogPlugin() = default;
    virtual void log(Level level
            , const Glib::ustring& msg
            , const std::source_location location) = 0;
    virtual void close()
    {
    }
protected:
    Glib::ustring m_prefix;
};

class FilePlugin
: public LogPlugin
{
public:
    FilePlugin(const char* prefix);
    explicit FilePlugin(const FilePlugin& orig) = delete;
    ~FilePlugin();

    void log(Level level
            , const Glib::ustring& msg
            , const std::source_location location) override;
    void setSizeLimit(goffset sizeLimit);
    goffset getSizeLimit();

    void close() override;
    void create();
    static constexpr auto DEFAULT_SIZELIMITI{102400ul};
    void createLogFile(const Glib::RefPtr<Gio::File>& file);

private:
    Glib::RefPtr<Gio::FileOutputStream> m_outstream;
    goffset m_sizeLimit;
};


class Log
{
public:
    Log(const std::shared_ptr<LogPlugin>& plugin);
    explicit Log(const Log& orig) = delete;
    virtual ~Log();

    void error(const Glib::ustring& msg
            , const std::source_location location = std::source_location::current());
    void warn(const Glib::ustring& msg
            , const std::source_location location = std::source_location::current());
    void info(const Glib::ustring& msg
            , const std::source_location location = std::source_location::current());
    void debug(const Glib::ustring& msg
            , const std::source_location location = std::source_location::current());
    void log(Level level
            , const Glib::ustring& msg
            , const std::source_location location = std::source_location::current());
    void log(Level level
            , std::function< Glib::ustring(void) >&& lambda
            , const std::source_location location = std::source_location::current());
    [[deprecated("see isLoggable(level,location)")]]
    inline bool isLoggable(Level level)
    {
        return level <= m_level;
    }
    bool isLoggableLocation(Level level, const std::source_location location = std::source_location::current());
    void addDiscreteLevel(const std::string& locationFileName, Level level);
    void removeDiscreteLevel(const std::string& locationFileName);
    [[deprecated("see logAdd")]]
    static void logNow(Level level
            , const Glib::ustring& msg
	    , const std::source_location location = std::source_location::current());
    // convenience function, logs to previously created logger
    static void logAdd(Level level
            , const Glib::ustring& msg
	    , const std::source_location location = std::source_location::current());
    // build to work with autotools DEBUG
    static void logAdd(const Glib::ustring& msg
            , int debug = 0
	    , const std::source_location location = std::source_location::current());
    // allow lazy evaluation of source string
    static void logAdd(Level level
            , std::function< Glib::ustring(void) >&& lambda
	    , const std::source_location location = std::source_location::current());
    Level getLevel();
    void setLevel(Level level);
    std::shared_ptr<LogPlugin> getPlugin();
    static Glib::ustring getTimestamp();
    static Level getLevel(const Glib::ustring& level);
    // this is a convenience method to use a unified log
    //   for different parts of a application.
    // The parameters are only honored on first invocation
    static std::shared_ptr<Log> create(const char* prefix, Type type = Type::Default);
    // get a global log if it exists
    static std::shared_ptr<Log> getGlobalLog();
    static const char* getLevel(Level level);   // these sames are shortened to 3
    static const char* getLevelFull(Level level);
    void close();
private:
    Level m_level;
    std::shared_ptr<LogPlugin> m_plugin;
    static std::shared_ptr<Log> m_log;
    // using string hashes for simplfied lookups for string and stringviews
    std::unordered_map<std::size_t, Level> m_locationLevels;
};


} /* namespace log */
} /* namespace psc */




template <>
struct psc::fmt::formatter<std::exception>
: psc::fmt::formatter<std::string>
{
    auto format(const std::exception& e, psc::fmt::format_context& ctx) const
    {
        auto exc = std::string("exception what ") + e.what();
        return psc::fmt::formatter<std::string>::format(exc, ctx);
    }
};

template <>
struct psc::fmt::formatter<std::ios_base::failure>
: psc::fmt::formatter<std::string>
{
    auto format(const std::ios_base::failure& e, psc::fmt::format_context& ctx) const
    {
        auto exc = std::string("ios_base::failure what ") + e.what() + " val "  + std::to_string(e.code().value()) + " err " + e.code().message();
        return psc::fmt::formatter<std::string>::format(exc, ctx);
    }
};

template <>
struct psc::fmt::formatter<Glib::Error>
: psc::fmt::formatter<std::string>
{
    auto format(const Glib::Error& e, psc::fmt::format_context& ctx) const
    {
        auto exc = std::string("Glib::Error what ") + e.what() + " code " + std::to_string(e.code());
        return psc::fmt::formatter<std::string>::format(exc, ctx);
    }
};
