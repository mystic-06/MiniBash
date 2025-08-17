#include <algorithm>
#include <iostream>
#include <filesystem>
#include <unistd.h>
#include <string>
#include <sstream>
#include <sys/wait.h>
#include <pwd.h>
#include <vector>

using namespace std;

void HandleCommand(const vector<string>& comVec) {
    vector<char*> args;
    for (const auto& s : comVec) {
        args.push_back(const_cast<char*>(s.c_str()));
    }
    args.push_back(nullptr);

    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
    }
    else if (pid == 0) {
        execvp(args[0], args.data());

        perror(args[0]);
        exit(EXIT_FAILURE);
    }
    else {
        int status;
        waitpid(pid, &status, 0);
    }

}
int main() {

    string workingDirectory = filesystem::current_path().string();
    string userName;
    string command;

    uid_t uid = getuid();
    struct passwd *pw = getpwuid(uid);

    if (pw != nullptr) {
        userName = pw->pw_name;
    } else {
        cerr << "Error: Could not retrieve username." << std::endl;
        return 1;
    }

    string homeDir = pw->pw_dir;;

    while (true) {
        string workingDirectory = filesystem::current_path().string();
        // Replace the home directory path with '~' if it matches
        if (workingDirectory.rfind(homeDir, 0) == 0) { // rfind checks if the string starts with homeDir
            workingDirectory.replace(0, homeDir.length(), "~");
        }
        cout << userName << "@device:" << workingDirectory << "$ ";

        if (!getline(cin,command)) {
            break;
        }

        stringstream commandStream(command);
        string token;
        vector<string> tokens;

        while (commandStream >> token) {
            tokens.push_back(token);
        }

        if (tokens.empty()) {
            continue;
        }
        else if (tokens[0] == "exit") {
            break;
        }
        else if (tokens[0] == "cd") {
            if (tokens.size() < 2) {
                if (chdir(homeDir.c_str()) != 0) {
                    perror("cd");
                }
            } else{
                if (chdir(tokens[1].c_str()) != 0) {
                    perror(tokens[1].c_str());
                }
            }
        }
        else{
            HandleCommand(tokens);
        }
    }
}