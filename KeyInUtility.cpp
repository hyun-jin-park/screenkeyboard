/**************************************************************************************************
 *
 *  Secure Key-In Utility for RPA
 *
 *  Copyright (c) 2024. All rights reserved.
 *
 *  DESCRIPTION
 *  -----------
 *  This utility simulates physical keyboard input to securely type text into Windows applications.
 *  It is designed to bypass security solutions that block programmatic text injection,
 *  making it suitable for RPA automation in high-security environments like financial applications.
 *
 *  REQUIREMENTS
 *  ------------
 *  - Windows 10 or later
 *  - C++17 compiler (e.g., MSVC, MinGW-w64)
 *
 *  COMPILATION (using MinGW-w64)
 *  -----------------------------
 *  g++ -o KeyInUtility.exe KeyInUtility.cpp -static -luser32 -DUNICODE -D_UNICODE
 *
 *  COMPILATION (using MSVC)
 *  ------------------------
 *  cl KeyInUtility.cpp /EHsc /link user32.lib
 *
 *  USAGE
 *  -----
 *  KeyInUtility.exe "Your text to type" [--delay <ms>]
 *
 **************************************************************************************************/

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>

// Forward declarations for functions to be implemented
void TypeString(const std::wstring& text, int delay);
void SendKey(WORD vkCode, bool shiftPressed, bool isKeyUp = false);
void DecomposeAndSendKoreanChar(wchar_t ch, int delay);
std::vector<wchar_t> DecomposeHangul(wchar_t hangul);
WORD GetVkCode(wchar_t ch, bool& shiftPressed);

/**
 * @brief Main entry point of the application.
 *
 * Parses command-line arguments and initiates the typing process.
 */
int wmain(int argc, wchar_t* argv[]) {
    // Set console output to UTF-8 to correctly display wide characters
    SetConsoleOutputCP(CP_UTF8);

    if (argc < 2 || argc > 4) {
        std::wcout << L"Secure Key-In Utility for RPA\n"
                   << L"Usage: " << argv[0] << L" \"Text to type\" [--delay <ms>]\n"
                   << L"Example: " << argv[0] << L" \"안녕하세요! Hello 123.\"\n"
                   << L"Example: " << argv[0] << L" \"Some text\" --delay 20\n";
        return 1;
    }

    std::wstring textToType;
    int delay = 0;

    // Argument parsing
    textToType = argv[1];

    if (argc == 4) {
        if (std::wstring(argv[2]) == L"--delay") {
            try {
                delay = std::stoi(argv[3]);
                if (delay < 0) {
                    std::wcerr << L"Error: Delay must be a non-negative integer." << std::endl;
                    return 1;
                }
            } catch (const std::invalid_argument& e) {
                std::wcerr << L"Error: Invalid delay value. Must be an integer." << std::endl;
                return 1;
            } catch (const std::out_of_range& e) {
                std::wcerr << L"Error: Delay value out of range." << std::endl;
                return 1;
            }
        } else {
            std::wcerr << L"Error: Unknown option " << argv[2] << std::endl;
            return 1;
        }
    }

    try {
        // Give the user a moment to switch to the target window
        std::wcout << L"Typing will start in 3 seconds. Please focus the target window..." << std::endl;
        Sleep(3000);

        TypeString(textToType, delay);

        std::wcout << L"\nTyping completed successfully." << std::endl;

    } catch (const std::exception& e) {
        std::wcerr << L"An error occurred: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}

/**
 * @brief Sends a single key press and release event using SendInput.
 *
 * @param vkCode The Virtual-Key code of the key to press.
 * @param shiftPressed True if the SHIFT key should be held down.
 */
void PressKey(WORD vkCode, bool shiftPressed) {
    std::vector<INPUT> inputs;
    INPUT input = {0};
    input.type = INPUT_KEYBOARD;

    // Press Shift if required
    if (shiftPressed) {
        input.ki.wVk = VK_SHIFT;
        input.ki.dwFlags = 0; // Key down
        inputs.push_back(input);
    }

    // Press the main key
    input.ki.wVk = vkCode;
    input.ki.dwFlags = 0; // Key down
    inputs.push_back(input);

    // Release the main key
    input.ki.wVk = vkCode;
    input.ki.dwFlags = KEYEVENTF_KEYUP;
    inputs.push_back(input);

    // Release Shift if it was pressed
    if (shiftPressed) {
        input.ki.wVk = VK_SHIFT;
        input.ki.dwFlags = KEYEVENTF_KEYUP;
        inputs.push_back(input);
    }

    SendInput(inputs.size(), inputs.data(), sizeof(INPUT));
}

/**
 * @brief Decomposes a Korean character and sends the corresponding key events.
 *
 * @param ch The Hangul character to type.
 * @param delay The delay in milliseconds between each Jamo keystroke.
 */
void DecomposeAndSendKoreanChar(wchar_t ch, int delay) {
    std::vector<wchar_t> jamos = DecomposeHangul(ch);
    for (wchar_t jamo : jamos) {
        bool shift = false;
        WORD vkCode = GetVkCode(jamo, shift);
        if (vkCode != 0) {
            PressKey(vkCode, shift);
            if (delay > 0) {
                Sleep(delay);
            }
        }
    }
}


/**
 * @brief Simulates typing a string of text.
 *
 * This function brings the currently active window to the foreground and then
 * iterates over the input string, sending key events for each character.
 */
void TypeString(const std::wstring& text, int delay) {
    HWND hwnd = GetForegroundWindow();
    if (hwnd == NULL) {
        throw std::runtime_error("Could not get handle of the foreground window.");
    }
    SetForegroundWindow(hwnd);
    Sleep(100); // Small delay to ensure focus is set.

    for (wchar_t ch : text) {
        if (ch >= HANGUL_START && ch <= HANGUL_END) {
            DecomposeAndSendKoreanChar(ch, delay);
        } else {
            bool shift = false;
            WORD vkCode = GetVkCode(ch, shift);
            if (vkCode != 0) {
                PressKey(vkCode, shift);
            } else {
                std::wcerr << L"Warning: Unsupported character '" << ch << L"' skipped." << std::endl;
            }
        }

        // Apply delay after each full character or symbol
        if (delay > 0 && !(ch >= HANGUL_START && ch <= HANGUL_END)) {
             Sleep(delay);
        }
    }
}

// Unicode constants for Hangul decomposition
constexpr int HANGUL_START = 0xAC00;
constexpr int HANGUL_END = 0xD7A3;
constexpr int JONGSEONG_COUNT = 28;
constexpr int JUNGSEONG_COUNT = 21;

// Basic Jamo characters that correspond to keyboard keys
const wchar_t CHOSEONG[] = {L'ㄱ', L'ㄲ', L'ㄴ', L'ㄷ', L'ㄸ', L'ㄹ', L'ㅁ', L'ㅂ', L'ㅃ', L'ㅅ', L'ㅆ', L'ㅇ', L'ㅈ', L'ㅉ', L'ㅊ', L'ㅋ', L'ㅌ', L'ㅍ', L'ㅎ'};
const wchar_t JUNGSEONG[] = {L'ㅏ', L'ㅐ', L'ㅑ', L'ㅒ', L'ㅓ', L'ㅔ', L'ㅕ', L'ㅖ', L'ㅗ', L'ㅘ', L'ㅙ', L'ㅚ', L'ㅛ', L'ㅜ', L'ㅝ', L'ㅞ', L'ㅟ', L'ㅠ', L'ㅡ', L'ㅢ', L'ㅣ'};
const wchar_t JONGSEONG[] = {L' ', L'ㄱ', L'ㄲ', L'ㄳ', L'ㄴ', L'ㄵ', L'ㄶ', L'ㄷ', L'ㄹ', L'ㄺ', L'ㄻ', L'ㄼ', L'ㄽ', L'ㄾ', L'ㄿ', L'ㅀ', L'ㅁ', L'ㅂ', L'ㅄ', L'ㅅ', L'ㅆ', L'ㅇ', L'ㅈ', L'ㅊ', L'ㅋ', L'ㅌ', L'ㅍ', L'ㅎ'}; // Index 0 is no Jongseong

// Mappings for decomposing composite Jamo into basic keystrokes
void DecomposeCompositeJamo(wchar_t jamo, std::vector<wchar_t>& result) {
    switch (jamo) {
        // Composite Vowels
        case L'ㅘ': result.push_back(L'ㅗ'); result.push_back(L'ㅏ'); break;
        case L'ㅙ': result.push_back(L'ㅗ'); result.push_back(L'ㅐ'); break;
        case L'ㅚ': result.push_back(L'ㅗ'); result.push_back(L'ㅣ'); break;
        case L'ㅝ': result.push_back(L'ㅜ'); result.push_back(L'ㅓ'); break;
        case L'ㅞ': result.push_back(L'ㅜ'); result.push_back(L'ㅔ'); break;
        case L'ㅟ': result.push_back(L'ㅜ'); result.push_back(L'ㅣ'); break;
        case L'ㅢ': result.push_back(L'ㅡ'); result.push_back(L'ㅣ'); break;
        // Composite Consonants
        case L'ㄳ': result.push_back(L'ㄱ'); result.push_back(L'ㅅ'); break;
        case L'ㄵ': result.push_back(L'ㄴ'); result.push_back(L'ㅈ'); break;
        case L'ㄶ': result.push_back(L'ㄴ'); result.push_back(L'ㅎ'); break;
        case L'ㄺ': result.push_back(L'ㄹ'); result.push_back(L'ㄱ'); break;
        case L'ㄻ': result.push_back(L'ㄹ'); result.push_back(L'ㅁ'); break;
        case L'ㄼ': result.push_back(L'ㄹ'); result.push_back(L'ㅂ'); break;
        case L'ㄽ': result.push_back(L'ㄹ'); result.push_back(L'ㅅ'); break;
        case L'ㄾ': result.push_back(L'ㄹ'); result.push_back(L'ㅌ'); break;
        case L'ㄿ': result.push_back(L'ㄹ'); result.push_back(L'ㅍ'); break;
        case L'ㅀ': result.push_back(L'ㄹ'); result.push_back(L'ㅎ'); break;
        case L'ㅄ': result.push_back(L'ㅂ'); result.push_back(L'ㅅ'); break;
        default: result.push_back(jamo); break; // Not a composite Jamo
    }
}

/**
 * @brief Decomposes a Hangul character into its constituent basic Jamo keystrokes.
 *
 * This function implements the standard Unicode decomposition formula and then
 * further breaks down composite jamo into sequences of basic jamo that
 * correspond to individual key presses.
 * e.g., '닭' -> 'ㄷ', 'ㅏ', 'ㄹ', 'ㄱ'
 */
std::vector<wchar_t> DecomposeHangul(wchar_t hangul) {
    std::vector<wchar_t> result;
    if (hangul >= HANGUL_START && hangul <= HANGUL_END) {
        int base = hangul - HANGUL_START;
        int choseong_idx = base / (JUNGSEONG_COUNT * JONGSEONG_COUNT);
        int jungseong_idx = (base % (JUNGSEONG_COUNT * JONGSEONG_COUNT)) / JONGSEONG_COUNT;
        int jongseong_idx = base % JONGSEONG_COUNT;

        // Choseong (always basic)
        result.push_back(CHOSEONG[choseong_idx]);

        // Jungseong (may be composite)
        DecomposeCompositeJamo(JUNGSEONG[jungseong_idx], result);

        // Jongseong (if it exists, may be composite)
        if (jongseong_idx > 0) {
            DecomposeCompositeJamo(JONGSEONG[jongseong_idx], result);
        }
    } else {
        // Not a Hangul syllable, return the character as is
        result.push_back(hangul);
    }
    return result;
}

/**
 * @brief Maps a character to its Virtual-Key Code and determines the shift state.
 *
 * This function provides a manual mapping from a character to a VK code,
 * ensuring it works independently of the system's keyboard layout.
 * It covers standard US QWERTY layout and the corresponding Korean 2-set (Dubeolsik) layout.
 *
 * @param ch The wide character to map.
 * @param shiftPressed A reference to a boolean that will be set to true if the
 *                     shift key is required for this character.
 * @return The corresponding Virtual-Key code. Returns 0 if the character is not supported.
 */
WORD GetVkCode(wchar_t ch, bool& shiftPressed) {
    shiftPressed = false;

    // Handle letters and numbers first
    if (ch >= L'a' && ch <= L'z') { return 'A' + (ch - L'a'); }
    if (ch >= L'A' && ch <= L'Z') { shiftPressed = true; return ch; }
    if (ch >= L'0' && ch <= L'9') { return ch; }

    // Handle special characters and Korean Jamo
    switch (ch) {
        // Shifted numbers (US layout)
        case L')': shiftPressed = true; return '0';
        case L'!': shiftPressed = true; return '1';
        case L'@': shiftPressed = true; return '2';
        case L'#': shiftPressed = true; return '3';
        case L'$': shiftPressed = true; return '4';
        case L'%': shiftPressed = true; return '5';
        case L'^': shiftPressed = true; return '6';
        case L'&': shiftPressed = true; return '7';
        case L'*': shiftPressed = true; return '8';
        case L'(': shiftPressed = true; return '9';

        // Other special characters (US layout)
        case L'`': return VK_OEM_3;
        case L'~': shiftPressed = true; return VK_OEM_3;
        case L'-': return VK_OEM_MINUS;
        case L'_': shiftPressed = true; return VK_OEM_MINUS;
        case L'=': return VK_OEM_PLUS;
        case L'+': shiftPressed = true; return VK_OEM_PLUS;
        case L'[': return VK_OEM_4;
        case L'{': shiftPressed = true; return VK_OEM_4;
        case L']': return VK_OEM_6;
        case L'}': shiftPressed = true; return VK_OEM_6;
        case L'\\': return VK_OEM_5;
        case L'|': shiftPressed = true; return VK_OEM_5;
        case L';': return VK_OEM_1;
        case L':': shiftPressed = true; return VK_OEM_1;
        case L'\'': return VK_OEM_7;
        case L'"': shiftPressed = true; return VK_OEM_7;
        case L',': return VK_OEM_COMMA;
        case L'<': shiftPressed = true; return VK_OEM_COMMA;
        case L'.': return VK_OEM_PERIOD;
        case L'>': shiftPressed = true; return VK_OEM_PERIOD;
        case L'/': return VK_OEM_2;
        case L'?': shiftPressed = true; return VK_OEM_2;
        case L' ': return VK_SPACE;

        // Korean 2-set Layout (Dubeolsik)
        // Consonants
        case L'ㅂ': return 'Q'; case L'ㅃ': shiftPressed = true; return 'Q';
        case L'ㅈ': return 'W'; case L'ㅉ': shiftPressed = true; return 'W';
        case L'ㄷ': return 'E'; case L'ㄸ': shiftPressed = true; return 'E';
        case L'ㄱ': return 'R'; case L'ㄲ': shiftPressed = true; return 'R';
        case L'ㅅ': return 'T'; case L'ㅆ': shiftPressed = true; return 'T';
        case L'ㅁ': return 'A';
        case L'ㄴ': return 'S';
        case L'ㅇ': return 'D';
        case L'ㄹ': return 'F';
        case L'ㅎ': return 'G';
        case L'ㅋ': return 'Z';
        case L'ㅌ': return 'X';
        case L'ㅊ': return 'C';
        case L'ㅍ': return 'V';
        // Vowels
        case L'ㅛ': return 'Y';
        case L'ㅕ': return 'U';
        case L'ㅑ': return 'I';
        case L'ㅐ': return 'O'; case L'ㅒ': shiftPressed = true; return 'O';
        case L'ㅔ': return 'P'; case L'ㅖ': shiftPressed = true; return 'P';
        case L'ㅗ': return 'H';
        case L'ㅓ': return 'J';
        case L'ㅏ': return 'K';
        case L'ㅣ': return 'L';
        case L'ㅠ': return 'B';
        case L'ㅜ': return 'N';
        case L'ㅡ': return 'M';

        default:
            return 0; // Unsupported character
    }
}
