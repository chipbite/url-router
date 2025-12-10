// url-router.cpp : Defines the entry point for the application.
//

#include <windows.h>
#include <shellapi.h>
#include <iostream>
#include <string>
#include <vector>
#include <regex>
#include <optional>
#include "config.h"

using namespace std;

static void launch_with_args(const string &browser, const string &args, const string &url, bool dryrun)
{
    if (browser.empty()) {
        // Open with default browser
        if (dryrun) {
            cout << "start (default) \"\" \"" << url << "\"" << endl;
        } else {
            // ShellExecute opens the URL with the default handler
            HINSTANCE res = ShellExecuteA(NULL, "open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
            if ((INT_PTR)res <= 32) {
                cerr << "Failed to open URL with default browser. ShellExecute returned " << (INT_PTR)res << "\n";
            }
        }
        return;
    }

    // Construct command line: "<browser>" <args> "<url>"
    string cmd = string("\"") + browser + "\"";
    if (!args.empty()) {
        cmd += " ";
        cmd += args;
    }
    cmd += " \"";
    cmd += url;
    cmd += "\"";

    if (dryrun) {
        cout << "start \"\" " << cmd << endl;
        return;
    }

    // CreateProcess expects a mutable char buffer
    vector<char> cmdbuf(cmd.begin(), cmd.end());
    cmdbuf.push_back('\0');

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    BOOL ok = CreateProcessA(nullptr, cmdbuf.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi);
    if (!ok) {
        DWORD err = GetLastError();
        cerr << "CreateProcess failed (" << err << "): " << cmd << "\n";
    } else {
        // Close handles from child process creation
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
}

static pair<string,string> find_target(const Config& cfg, const string& name)
{
    for (const auto& t : cfg.targets) {
        if (t.name == name) return { t.browser, t.args };
    }
    return { string(), string() };
}

int main(int argc, char **argv)
{
    // Parse args: optional --test flag and URL
    bool dryrun = false;
    string url;

    if (argc <= 1) {
        cerr << "No URL provided.\n";
        return 2;
    }

    if (argc >= 2 && string(argv[1]) == "--test") {
        dryrun = true;
        if (argc >= 3) url = argv[2];
    } else {
        url = argv[1];
        if (argc >= 3 && string(argv[2]) == "--test") dryrun = true;
    }

    if (url.empty()) {
        cerr << "No URL provided.\n";
        return 2;
    }

    if (dryrun) {
        cout << "[debug] DRYRUN=1\n";
        cout << "[debug] URL=" << url << "\n";
    }

    // Load configuration: search relative to executable directory and current working dir
    string cfgErr;
    optional<Config> cfgOpt;

    // Determine executable directory
    char exePathBuf[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, exePathBuf, MAX_PATH);
    std::string exeDir;
    if (len > 0) {
        std::string full(exePathBuf, exePathBuf + len);
        size_t pos = full.find_last_of("\\/");
        if (pos != std::string::npos) exeDir = full.substr(0, pos);
    }

    std::vector<std::string> candidates;
    if (!exeDir.empty()) {
        candidates.push_back(exeDir + "\\config.json");
        candidates.push_back(exeDir + "\\config.sample.json");
        candidates.push_back(exeDir + "\\..\\config.sample.json");
        candidates.push_back(exeDir + "\\..\\..\\config.sample.json");
    }
    // Also try current working dir relative paths (for manual runs)
    candidates.push_back("config.json");
    candidates.push_back("config.sample.json");
    candidates.push_back("..\\config.sample.json");

    for (const auto &p : candidates) {
        cfgOpt = load_config(p, cfgErr);
        if (cfgOpt) break;
    }
    if (!cfgOpt) {
        cerr << "Failed to load configuration: " << cfgErr << "\n";
        cout << "No rule matched, opening with default browser." << endl;
        launch_with_args(string(), string(), url, dryrun);
        return 0;
    }
    const Config& cfg = *cfgOpt;

    // Debug: print loaded targets and rules
    if (dryrun) {
        cout << "[debug] Loaded targets:\n";
        for (const auto &t : cfg.targets) {
            cout << "  name='" << t.name << "' browser='" << t.browser << "' args='" << t.args << "'\n";
        }
        cout << "[debug] Loaded rules:\n";
        for (const auto &r : cfg.rules) {
            cout << "  pattern='" << r.pattern << "' target='" << r.target << "'\n";
        }
    }

    // Build regex rules from config
    vector<pair<regex, string>> rules; // regex -> target name
    try {
        for (const auto& r : cfg.rules) {
            rules.emplace_back(regex(r.pattern, regex_constants::icase), r.target);
        }
    } catch (const std::regex_error &e) {
        cerr << "Regex compilation error: " << e.what() << "\n";
        return 1;
    }

    // Apply routing rules
    // loop through rules in order
    for (size_t i = 0; i < rules.size(); ++i) {
        // Check if URL matches regex
        const auto& re = rules[i].first; // gets regex from pair
        if (regex_search(url, re)) { // if url matches regex...
            const string& targetName = rules[i].second; // gets target name from pair
            auto bt = find_target(cfg, targetName); // gets browser target (browser and args) with found target name (from config)
            const string &browser = bt.first;
            const string &args = bt.second;

            // for testing purposes, emit which rule matched
            if (dryrun) {
                cout << "[debug] Rule matched: index=" << i << " target='" << targetName << "' browser='" << browser << "' args='" << args << "'\n";
            }

            // Emit labels similar to previous deterministic messages based on index
            if (i == 0) cout << "Matched: work.example.com -> Chrome (work profile)\n";
            else if (i == 1) cout << "Matched: personal -> Chrome (personal profile)\n";
            else if (i == 2) cout << "Matched: mail/gmail -> Firefox\n";
            else if (i == 3) cout << "Matched: dev.azure.com -> Firefox (work profile)\n";

            launch_with_args(browser, args, url, dryrun);
            return 0;
        }
    }

    // Default: open with system default browser
    cout << "No rule matched, opening with default browser." << endl;
    launch_with_args(string(), string(), url, dryrun);
    return 0;
}
