/*
 * Copyright (c) 2015-2024 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_STR_SCANNER_HPP
#define BABELTRACE_CPP_COMMON_BT2C_STR_SCANNER_HPP

#include <cstdlib>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

#include "common/assert.h"
#include "cpp-common/bt2c/logging.hpp"
#include "cpp-common/bt2c/regex.hpp"

#include "text-loc.hpp"

namespace bt2c {

/*
 * Abstract base string scanner.
 *
 * A string scanner (lexer) wraps an input string view and scans
 * specific characters and sequences of characters, managing a
 * current position.
 *
 * This class is abstract: you inherit it to implement a concrete
 * scanner for a specific grammar.
 *
 * When you call the various tryScan*() methods to try to scan some
 * contents, the methods advance the current position on success. They
 * also automatically skip leading “noise” first (see skipNoise()).
 *
 * The supported base constructs are:
 *
 * ╔══════════════════════════════════════════╤════════════════════╗
 * ║ Construct                                │ Scanning method    ║
 * ╠══════════════════════════════════════════╪════════════════════╣
 * ║ Constant unsigned decimal integer (up to │ tryScanConstUInt() ║
 * ║ 18,446,744,073,709,551,615)              │                    ║
 * ╟──────────────────────────────────────────┼────────────────────╢
 * ║ Constant signed decimal integer          │ tryScanConstSInt() ║
 * ║ (-9,223,372,036,854,775,808 to           │                    ║
 * ║ 9,223,372,036,854,775,807)               │                    ║
 * ╟──────────────────────────────────────────┼────────────────────╢
 * ║ Exact string                             │ tryScanToken()     ║
 * ╚══════════════════════════════════════════╧════════════════════╝
 *
 * A concrete subclass adds its own tryScan*() methods on top of the
 * ones this class already offers, and has access to a few protected
 * primitives to help implement those methods without having to
 * reimplement position/line tracking:
 *
 * • _tryScanAnyChar()
 * • _incrAt()
 * • _incrAtWithNewlineCheck()
 * • _decrAt()
 * • _tryScanLitStr()
 * • _tryScanUnquotedStr()
 * • _tryScanConstReal()
 * • _skipWhitespaces()
 *
 * A subclass overrides _skipNoise(), which this class calls before
 * scanning within each tryScan*() method, to skip whatever “noise”
 * (whitespace and/or, for example, comments) may appear between
 * scanned constructs in its own grammar. Such an override typically
 * calls _skipWhitespaces() as part of, or as the entirety of, its own
 * noise skipping logic. The default implementation of _skipNoise()
 * does nothing.
 *
 * This class also supports backtracking with save(), accept(), and
 * reject(). Prefer `StrScannerRejecter` for RAII-based backtracking.
 *
 * NOTE: You must use this class in libbabeltrace2 context because
 * it appends causes to the error of the current thread and throws
 * on error.
 */
class StrScanner
{
public:
    /* String view iterator */
    using Iter = std::string_view::const_iterator;

    /*
     * Destroys this string scanner.
     */
    virtual ~StrScanner() = 0;

    /*
     * Current position within the wrapped string.
     */
    Iter at() const noexcept
    {
        return _mAt;
    }

    /*
     * Sets the current position within the wrapped string to `at`.
     *
     * `at` must be within [`str().begin()`, `str().end()`].
     *
     * WARNING: This may corrupt the current text location (loc())
     * if the string between at() and `at` includes one or more
     * newline characters.
     */
    void at(const Iter at) noexcept
    {
        BT_ASSERT_DBG(at >= _mStr.begin() && at <= _mStr.end());
        _mAt = at;
    }

    /*
     * Wrapped string.
     */
    std::string_view str() const noexcept
    {
        return _mStr;
    }

    /*
     * Number of characters left until `str().end()`.
     */
    std::size_t charsLeft() const noexcept
    {
        return _mStr.end() - _mAt;
    }

    /*
     * Current text location.
     *
     * This method uses the value of the `baseOffset` parameter of
     * StrScanner(std::string_view, std::size_t, const Logger&) when you
     * built this string scanner as the base offset of the text location
     * to build.
     */
    TextLoc loc() const noexcept
    {
        return TextLoc {_mBaseOffset + static_cast<std::size_t>(_mAt - _mStr.begin()), _mNbLines,
                        static_cast<std::size_t>(_mAt - _mLineBegin)};
    }

    /*
     * Whether or not the end of the wrapped string is reached.
     */
    bool isDone() const noexcept
    {
        return _mAt == _mStr.end();
    }

    /*
     * Character at the current position.
     *
     * isDone() must return false.
     */
    char curChar() const noexcept
    {
        BT_ASSERT_DBG(!this->isDone());
        return *_mAt;
    }

    /*
     * Skips leading “noise” at the current position, updating the
     * current position.
     *
     * Each tryScan*() method of this class already calls this method
     * before scanning: you may still call it directly, for example to
     * get an accurate loc() before such a call.
     *
     * See also _skipNoise().
     */
    void skipNoise() noexcept
    {
        this->_skipNoise();
    }

    /*
     * Resets this string scanner, setting the current position
     * to `str().begin()`.
     */
    void reset();

    /*
     * Pushes the current position on the position stack.
     *
     * Call this before calling one or more scanning methods of which
     * the result could be reverted.
     *
     * You must remove this new entry from the stack by calling accept()
     * or reject().
     *
     * See also `StrScannerRejecter`.
     */
    void save()
    {
        _mStack.push_back({_mAt, _mLineBegin, _mNbLines});
    }

    /*
     * Accepts the content scanned since the latest call to save().
     *
     * This method removes an entry from the top of the position stack
     * without changing the current position.
     *
     * See also reject().
     */
    void accept()
    {
        BT_ASSERT_DBG(!_mStack.empty());
        _mStack.pop_back();
    }

    /*
     * Rejects the content scanned since the latest call to save().
     *
     * This method removes an entry from the top of the position stack,
     * and also restores the current position and line information to
     * the saved values.
     *
     * See also accept().
     */
    void reject();

    /*
     * Tries to scan and decode a constant integer string, possibly
     * negative if `ValT` (either `unsigned long long` or `long long`)
     * is signed.
     *
     * If `AllowPrefixesV` is true, then the following prefixes
     * are supported:
     *
     * `0x`:
     * `0X`:
     *     Hexadecimal.
     *
     * `0b`:
     * `0B`:
     *     Binary.
     *
     * `0`:
     *     Octal.
     *
     * When `AllowPrefixesV` is false (the default), only decimal
     * integers are supported.
     *
     * Valid examples:
     *
     * • `9283`
     * • `-42`
     * • `0`
     *
     * Additional valid examples when `AllowPrefixesV` is true:
     *
     * • `0x1f3a`
     * • `0b1101`
     * • `0777`
     *
     * Calls _skipNoise() before scanning.
     *
     * Sets the current position to _after_ this constant integer string
     * on success.
     *
     * Returns the decoded constant integer on success, or
     * `std::nullopt` if the method couldn't scan a constant integer.
     *
     * See also tryScanConstUInt() and tryScanConstSInt().
     */
    template <typename ValT, bool AllowPrefixesV = false>
    std::optional<ValT> tryScanConstInt() noexcept;

    /*
     * Alias of tryScanConstInt() with `unsigned long long`.
     *
     * See also tryScanConstSInt().
     */
    template <bool AllowPrefixesV = false>
    std::optional<unsigned long long> tryScanConstUInt() noexcept
    {
        return this->tryScanConstInt<unsigned long long, AllowPrefixesV>();
    }

    /*
     * Alias of tryScanConstInt() with `long long`.
     *
     * See also tryScanConstUInt().
     */
    template <bool AllowPrefixesV = false>
    std::optional<long long> tryScanConstSInt() noexcept
    {
        return this->tryScanConstInt<long long, AllowPrefixesV>();
    }

    /*
     * Tries to scan the exact string `token`, returning true on
     * success, or false if it couldn't scan `token`.
     *
     * Calls _skipNoise() before scanning.
     *
     * Sets the current position to _after_ the token on success.
     */
    bool tryScanToken(std::string_view token) noexcept;

private:
    /*
     * A frame of the position stack.
     */
    struct _tStackFrame final
    {
        Iter at;
        Iter lineBegin;
        std::size_t nbLines;
    };

    /*
     * Tries to negate `ullVal` as a signed integer value if `ValT` is
     * signed and `negate` is true, returning `std::nullopt` if it
     * can't.
     *
     * Always succeeds when `ValT` is unsigned.
     */
    template <typename ValT>
    static std::optional<ValT> _tryNegateConstInt(unsigned long long ullVal, bool negate) noexcept;

    /*
     * Tries to scan a binary integer (after the `0b`/`0B` prefix has
     * already been consumed), returning `std::nullopt` if not
     * possible.
     */
    template <typename ValT>
    std::optional<ValT> _tryScanConstBinInt(bool negate) noexcept;

    /*
     * Tries to scan a constant integer in base `BaseV` (after any
     * prefix has already been consumed), returning `std::nullopt` if
     * not possible.
     */
    template <typename ValT, int BaseV>
    std::optional<ValT> _tryScanConstIntWithBase(bool negate) noexcept;

    /*
     * Handles a `\u` escape sequence, appending the UTF-8-encoded
     * Unicode character to `_mStrBuf` on success, or throwing `Error`
     * on error.
     *
     * `at` is the position of the first hexadecimal character
     * after `\u`.
     */
    void _appendEscapedUnicodeChar(Iter at);

    /*
     * Handles an octal escape sequence (`\` followed by one to three
     * octal digits), appending the decoded byte to `_mStrBuf` on
     * success, or throwing `Error` on error.
     *
     * `_mAt[0]` is `\` and `_mAt[1]` is the first octal digit.
     */
    void _appendEscapedOctalChar();

    /*
     * Handles a `\x` or `\X` hexadecimal escape sequence, appending
     * the decoded byte to `_mStrBuf` on success, or throwing `Error`
     * on error.
     *
     * `_mAt[0]` is `\` and `_mAt[1]` is `x` or `X`.
     */
    void _appendEscapedHexChar();

    /*
     * Tries to append an escaped character to `_mStrBuf` from the
     * escape sequence characters at the current positin, considering
     * the characters of `escapeSeqStartList`, `\`, and `"` as escape
     * sequence starting characters.
     */
    bool _tryAppendEscapedChar(std::string_view escapeSeqStartList);

protected:
    /*
     * Builds a string scanner, wrapping the string `str` and logging
     * with `logger` on error.
     *
     * When the created string scanner logs or appends a cause to the
     * error of the current thread, it uses `baseOffset` to format the
     * text location (`TextLoc`) part of the error message.
     *
     * The created string scanner remains valid as long as `str`
     * isn't modified.
     *
     * A subclass constructor uses this to initialize its
     * `StrScanner` base.
     */
    explicit StrScanner(std::string_view str, std::size_t baseOffset, const Logger& logger);

    /*
     * Like StrScanner(std::string_view, std::size_t, const Logger&),
     * but with `baseOffset` set to 0.
     */
    explicit StrScanner(std::string_view str, const Logger& logger);

    /*
     * Tries to scan a double-quoted literal string, considering the
     * characters of `escapeSeqStartList`, `\`, and `"` as escape
     * sequence starting characters.
     *
     * If `escapeSeqStartList` includes `u`, then a `\u` escape sequence
     * is interpreted as in JSON (<https://www.json.org/>), that is,
     * four hexadecimal characters which represent the value of a single
     * Unicode codepoint.
     *
     * If `escapeSeqStartList` includes `0`, then a `\` followed by one
     * to three octal digits (`0` to `7`) is an octal escape sequence;
     * the resulting byte value must be less than 256.
     *
     * If `escapeSeqStartList` includes `x` or `X`, then a `\x` or `\X`
     * followed by one or more hexadecimal digits is a hexadecimal
     * escape sequence; the resulting byte value must be less than 256.
     *
     * Valid examples:
     *
     * • `"salut!"`
     * • `"en circulation\nYves?"`
     * • `"ω often represents angular velocity in physics"`
     * • `"\101\x42"` (`AB`)
     *
     * Calls _skipNoise() before scanning.
     *
     * Sets the current position to _after_ the closing double quote
     * on success.
     *
     * Logs and appends a cause to the error of the current thread,
     * throwing `bt2c::Error`, if the scanning method finds an invalid
     * escape sequence or an illegal control character.
     *
     * A subclass can use this method to implement its own
     * tryScanLitStr() method (with or without parameters), matching its
     * own grammar.
     *
     * Returns a view of the escaped string, _without_ beginning/end
     * double quotes, on success, or `std::nullopt` if there's
     * no double-quoted literal string (or if the method reaches
     * `str().end()` before a closing `"`).
     *
     * The returned string view remains valid as long as you don't call
     * any method of this string scanner.
     */
    std::optional<std::string_view> _tryScanLitStr(std::string_view escapeSeqStartList);

    /*
     * Tries to scan an unquoted string (`[_a-zA-Z][_a-zA-Z0-9]*`,
     * adding the characters of `extraFirstChars` to the first set and
     * the characters of `extraOtherChars` to the second set), placing
     * the current position after the string on success.
     *
     * In other words, `extraFirstChars` contains additional characters
     * which are allowed as the first character of the string, while
     * `extraOtherChars` contains additional characters which are
     * allowed after the first character of the string.
     *
     * Calls _skipNoise() before scanning.
     *
     * A subclass can use this method to implement its own unquoted
     * string scanning method, matching its own grammar.
     *
     * Returns a view of the scanned string on success, or an empty view
     * if there's no such unquoted string.
     *
     * The returned view points into the wrapped string (str()),
     * therefore it remains valid as long as this string scanner exists
     * (and str() isn't modified).
     */
    std::string_view _tryScanUnquotedStr(std::string_view extraFirstChars = {},
                                         std::string_view extraOtherChars = {}) noexcept;

    /*
     * Skips “noise” at the current position, updating the
     * current position.
     *
     * Each tryScan*() method of this class calls this method
     * before scanning.
     *
     * The default implementation does nothing.
     *
     * A subclass whose grammar needs to skip more than whitespaces (for
     * example, comments) between scanned constructs overrides this
     * method, typically calling _skipWhitespaces() as part of its own
     * noise skipping logic.
     *
     * See also skipNoise().
     */
    virtual void _skipNoise() noexcept
    {
    }

    /*
     * Skips all the following whitespaces, updating the current
     * position accordingly.
     *
     * A concrete _skipNoise() implementation can use this method to
     * skip whitespaces as part of, or as the entirety of, its own
     * noise-skipping logic.
     */
    void _skipWhitespaces() noexcept;

    /*
     * Tries to scan any character, returning it and advancing the
     * current position on success, or returning `-1` if the current
     * position is `str().end()`.
     */
    int _tryScanAnyChar() noexcept
    {
        if (this->isDone()) {
            return -1;
        }

        const auto c = *_mAt;

        this->_incrAt();
        return c;
    }

    /*
     * Increments the current position by `count` characters.
     *
     * What charsLeft() returns must be greater than or equal
     * to `count`.
     *
     * WARNING: This method does not check for newline characters
     * amongst the skipped ones: it doesn't update the line count or the
     * line beginning position. Use _incrAtWithNewlineCheck() instead
     * when the single character you're advancing over may be a newline
     * and you need loc() to remain accurate.
     */
    void _incrAt(const std::size_t count = 1) noexcept
    {
        _mAt += count;
        BT_ASSERT_DBG(_mAt <= _mStr.end());
    }

    /*
     * Increments the current position by one character, first checking
     * whether that character is a newline and, if so, updating the line
     * count and line beginning position accordingly.
     *
     * A subclass can use this method instead of _incrAt() to advance
     * the current position by one character while scanning some
     * contents which may contain newline characters, such as the inner
     * characters of a literal string, so that loc() remains accurate.
     *
     * isDone() must return false.
     */
    void _incrAtWithNewlineCheck() noexcept
    {
        BT_ASSERT_DBG(!this->isDone());

        if (*_mAt == '\n') {
            ++_mNbLines;
            _mLineBegin = _mAt + 1;
        }

        this->_incrAt();
    }

    /*
     * Decrements the current position by `count` characters.
     *
     * The current position must be at least `count` characters
     * after `str().begin()`.
     *
     * WARNING: This method does not update the line count or the line
     * beginning position: it only moves the current position back,
     * assuming you're only rewinding over characters which can't have
     * updated this line tracking state in the first place (typically
     * to backtrack after a failed multi-character lookahead), not over
     * previously consumed newline characters.
     */
    void _decrAt(const std::size_t count = 1) noexcept
    {
        _mAt -= count;
        BT_ASSERT_DBG(_mAt >= _mStr.begin());
    }

    /*
     * Tries to scan and decode a constant real number string whose
     * textual form, anchored at the current position, matches the
     * regular expression `regex`, returning `std::nullopt` if it
     * doesn't match, or if std::strtod() fails to parse it.
     *
     * This is needed, instead of simply calling std::strtod() directly,
     * because std::strtod() accepts more formats than a specific
     * grammar may support.
     *
     * A subclass can use this method to implement its own
     * tryScanConstReal() method, matching its own grammar,
     * without reimplementing the std::strtod() parsing and error
     * handling logic.
     *
     * Calls _skipNoise() before scanning.
     *
     * Sets the current position to _after_ the scanned constant real
     * number string on success.
     *
     * `regex` must not be able to match a string containing a newline
     * character: on success, this method jumps the current position
     * to _after_ the match using at() directly, which doesn't update
     * the line count or the line beginning position (see the warning
     * of at()).
     *
     * Returns the decoded constant real number on success, or
     * `std::nullopt` if the method couldn't scan a constant
     * real number.
     */
    std::optional<double> _tryScanConstReal(const bt2c::Regex& regex) noexcept;

private:
    /* Viewed string, given by user */
    std::string_view _mStr;

    /* Current position within `_mStr` */
    Iter _mAt;

    /* Beginning of the current line */
    Iter _mLineBegin;

    /* Number of lines scanned so far */
    std::size_t _mNbLines = 0;

    /* String buffer, used by _tryScanLitStr() */
    std::string _mStrBuf;

    /* Base offset for error messages */
    std::size_t _mBaseOffset;

    /* Logging configuration */
    Logger _mLogger;

    /* Position stack for backtracking */
    std::vector<_tStackFrame> _mStack;
};

template <typename ValT>
std::optional<ValT> StrScanner::_tryNegateConstInt(const unsigned long long ullVal,
                                                   const bool negate) noexcept
{
    /* Check for overflow */
    if constexpr (std::is_signed_v<ValT>) {
        constexpr auto llMaxAsUll =
            static_cast<unsigned long long>(std::numeric_limits<long long>::max());

        if (negate) {
            if (ullVal > llMaxAsUll + 1) {
                return std::nullopt;
            }
        } else {
            if (ullVal > llMaxAsUll) {
                return std::nullopt;
            }
        }
    }

    /* Success: negate if needed, then cast */
    if (negate) {
        return static_cast<ValT>(0ULL - ullVal);
    }

    return static_cast<ValT>(ullVal);
}

template <typename ValT>
std::optional<ValT> StrScanner::_tryScanConstBinInt(const bool negate) noexcept
{
    const auto initAt = _mAt;

    /* Accumulate `0` and `1` characters */
    auto ullVal = 0ULL;
    auto nbBits = 0;

    while (!this->isDone()) {
        if (*_mAt != '0' && *_mAt != '1') {
            break;
        }

        if (nbBits >= 64) {
            /* Too many bits */
            this->at(initAt);
            return std::nullopt;
        }

        ullVal = (ullVal << 1) | static_cast<unsigned long long>(*_mAt - '0');
        ++nbBits;
        this->_incrAt();
    }

    if (nbBits == 0) {
        /* `0b`/`0B` not followed by `0` or `1` */
        this->at(initAt);
        return std::nullopt;
    }

    const auto val = StrScanner::_tryNegateConstInt<ValT>(ullVal, negate);

    if (!val) {
        this->at(initAt);
    }

    return val;
}

template <typename ValT, int BaseV>
std::optional<ValT> StrScanner::_tryScanConstIntWithBase(const bool negate) noexcept
{
    /*
     * Reject a `0x`/`0X` prefix at this level: std::strtoull() with
     * base 16 would happily accept it, but the caller already handled
     * such a prefix.
     */
    if constexpr (BaseV == 16) {
        if (this->charsLeft() >= 2 && _mAt[0] == '0' && (_mAt[1] == 'x' || _mAt[1] == 'X')) {
            return std::nullopt;
        }
    }

    if (this->isDone() || !std::isxdigit(*_mAt)) {
        return std::nullopt;
    }

    /* Parse */
    char *strEnd = nullptr;
    const auto ullVal = std::strtoull(&(*_mAt), &strEnd, BaseV);

    if ((ullVal == 0 && &(*_mAt) == strEnd) || errno == ERANGE) {
        /* Couldn't parse */
        errno = 0;
        return std::nullopt;
    }

    /* Negate if needed */
    const auto val = StrScanner::_tryNegateConstInt<ValT>(ullVal, negate);

    if (val) {
        /* Success: update current position */
        this->at(_mStr.begin() + (strEnd - _mStr.data()));
    }

    return val;
}

template <typename ValT, bool AllowPrefixesV>
std::optional<ValT> StrScanner::tryScanConstInt() noexcept
{
    static_assert(std::is_same_v<ValT, long long> || std::is_same_v<ValT, unsigned long long>,
                  "`ValT` is `long long` or `unsigned long long`.");

    this->_skipNoise();

    /* Backup if we can't scan completely */
    const auto initAt = _mAt;

    /* Scan initial character */
    const auto c = this->_tryScanAnyChar();

    if (c < 0) {
        /* Nothing left */
        return std::nullopt;
    }

    /* Check for negation */
    const bool negate = (c == '-');

    if constexpr (!std::is_signed_v<ValT>) {
        if (negate) {
            /* Can't negate an unsigned integer */
            this->at(initAt);
            return std::nullopt;
        }
    }

    if (!negate) {
        /* No negation: rewind */
        this->_decrAt();
    }

    /*
     * Only allow a digit at this point: std::strtoull() below supports
     * an initial `+`, but this scanner doesn't.
     */
    if (this->isDone() || !std::isdigit(*_mAt)) {
        this->at(initAt);
        return std::nullopt;
    }

    /* Check for a radix prefix */
    if constexpr (AllowPrefixesV) {
        if (*_mAt == '0' && this->charsLeft() >= 2) {
            if (_mAt[1] == 'b' || _mAt[1] == 'B') {
                /* Binary */
                this->_incrAt(2);

                const auto val = this->_tryScanConstBinInt<ValT>(negate);

                if (!val) {
                    this->at(initAt);
                }

                return val;
            } else if (_mAt[1] == 'x' || _mAt[1] == 'X') {
                /* Hexadecimal */
                this->_incrAt(2);

                const auto val = this->_tryScanConstIntWithBase<ValT, 16>(negate);

                if (!val) {
                    this->at(initAt);
                }

                return val;
            } else if (_mAt[1] >= '0' && _mAt[1] <= '7') {
                /* Octal (the leading `0` is part of the octal digits) */
                const auto val = this->_tryScanConstIntWithBase<ValT, 8>(negate);

                if (!val) {
                    this->at(initAt);
                }

                return val;
            }
        }
    }

    /* Decimal */
    const auto val = this->_tryScanConstIntWithBase<ValT, 10>(negate);

    if (!val) {
        this->at(initAt);
    }

    return val;
}

/*
 * String scanner rejecter (RAII).
 *
 * Automatically calls StrScanner::save() on construction and
 * StrScanner::reject() on destruction, unless you call accept() or
 * reject() manually first.
 */
class StrScannerRejecter final
{
public:
    /*
     * Builds a string scanner rejecter, managing the string
     * scanner `ss`.
     *
     * Immediately calls `ss.save()`.
     */
    explicit StrScannerRejecter(StrScanner& ss) noexcept
        : _mSs {&ss}
    {
        _mSs->save();
    }

    /*
     * Destroys this string scanner rejecter.
     *
     * If neither accept() nor reject() was called, then this destructor
     * calls StrScanner::reject() on the managed string scanner.
     */
    ~StrScannerRejecter()
    {
        if (_mReject) {
            _mSs->reject();
        }
    }

    /* Disable copy/move operations to simplify */
    StrScannerRejecter(const StrScannerRejecter&) = delete;
    StrScannerRejecter& operator=(const StrScannerRejecter&) = delete;
    StrScannerRejecter(StrScannerRejecter&&) = delete;
    StrScannerRejecter& operator=(StrScannerRejecter&&) = delete;

    /*
     * Accepts the content scanned since construction.
     *
     * Calls StrScanner::accept() on the managed string scanner and
     * inhibits a future rejection by this rejecter.
     */
    void accept()
    {
        _mSs->accept();
        _mReject = false;
    }

    /*
     * Rejects the content scanned since construction.
     *
     * Calls StrScanner::reject() on the managed string scanner and
     * inhibits a future rejection by this rejecter.
     */
    void reject()
    {
        _mSs->reject();
        _mReject = false;
    }

private:
    bool _mReject = true;
    StrScanner *_mSs;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_STR_SCANNER_HPP */
