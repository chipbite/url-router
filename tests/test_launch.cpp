#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <windows.h>
#include <cstdio>

#ifndef TEST_BINARY_PATH
#error TEST_BINARY_PATH not defined
#endif

static std::string run_process_capture(const std::vector<std::string>& args)
{
    // Build command line: join args with spaces, quoting as needed
    std::string cmdline;
    for (size_t i = 0; i < args.size(); ++i) {
        if (i) cmdline += ' ';
        cmdline += '"';
        cmdline += args[i];
        cmdline += '"';
    }

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = NULL;

    HANDLE stdout_read = NULL;
    HANDLE stdout_write = NULL;
    if (!CreatePipe(&stdout_read, &stdout_write, &sa, 0)) {
        return "CreatePipe failed";
    }
    // Ensure the read handle is not inherited
    SetHandleInformation(stdout_read, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.hStdOutput = stdout_write;
    si.hStdError = stdout_write;
    si.dwFlags |= STARTF_USESTDHANDLES;

    PROCESS_INFORMATION pi{};

    // Create a mutable copy of the command line
    std::vector<char> cmdbuf(cmdline.begin(), cmdline.end());
    cmdbuf.push_back('\0');

    BOOL ok = CreateProcessA(NULL, cmdbuf.data(), NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi);
    // Close the write end in parent so we can read EOF
    CloseHandle(stdout_write);
    if (!ok) {
        DWORD err = GetLastError();
        CloseHandle(stdout_read);
        return std::string("CreateProcess failed: ") + std::to_string(err);
    }

    std::string output;
    constexpr DWORD bufSize = 4096;
    char buffer[bufSize];
    DWORD bytesRead = 0;
    while (true) {
        BOOL res = ReadFile(stdout_read, buffer, bufSize, &bytesRead, NULL);
        if (!res || bytesRead == 0) break;
        output.append(buffer, buffer + bytesRead);
    }

    // Wait for process to exit
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(stdout_read);

    return output;
}

// a list of tests for launch_dryrun behavior
// an array of pairs of strings, each containing a URL and expected output substring

static const std::vector<std::pair<std::string, std::string>> dryrun_cases = {
    {"https://work.example.com/path", "Matched: work.example.com"},
    {"https://unknown.example.com/", "No rule matched"},
    {"https://mail.google.com/", "Matched: mail/gmail"}
};

TEST(LaunchDryRun, WorkRule)
{
    std::string exe = TEST_BINARY_PATH;
    std::vector<std::string> args = { exe, "--test", "https://work.example.com/path" };
    std::string out = run_process_capture(args);
    if (out.find("DRYRUN=1") == std::string::npos) {
        std::cerr << "Captured output:\n" << out << std::endl;
    }
    EXPECT_NE(out.find("DRYRUN=1"), std::string::npos);
    EXPECT_NE(out.find("Matched: work.example.com"), std::string::npos);
    EXPECT_NE(out.find("chrome.exe"), std::string::npos);
    EXPECT_NE(out.find("Profile 2"), std::string::npos);
}

TEST(LaunchDryRun, DefaultRule)
{
    std::string exe = TEST_BINARY_PATH;
    std::vector<std::string> args = { exe, "--test", "https://unknown.example.com/" };
    std::string out = run_process_capture(args);
    if (out.find("DRYRUN=1") == std::string::npos) {
        std::cerr << "Captured output:\n" << out << std::endl;
    }
    EXPECT_NE(out.find("DRYRUN=1"), std::string::npos);
    EXPECT_NE(out.find("No rule matched"), std::string::npos);
    EXPECT_NE(out.find("start (default)"), std::string::npos);
}

TEST(LaunchDryRun, MailRule)
{
    std::string exe = TEST_BINARY_PATH;
    std::vector<std::string> args = { exe, "--test", "https://mail.google.com/" };
    std::string out = run_process_capture(args);
    if (out.find("DRYRUN=1") == std::string::npos) {
        std::cerr << "Captured output:\n" << out << std::endl;
    }
    EXPECT_NE(out.find("DRYRUN=1"), std::string::npos);
    EXPECT_NE(out.find("Matched: mail/gmail"), std::string::npos);
    EXPECT_NE(out.find("chrome.exe"), std::string::npos);
    EXPECT_NE(out.find("Profile 2"), std::string::npos);
}
