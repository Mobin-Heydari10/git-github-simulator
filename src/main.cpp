#include <iostream>
#include <sstream>
#include <string>
#include <stdexcept>
#include "Repository.h"
#include "FileSystem.h"

using namespace std;

string getQuotedText(string text, string errorMessage) {
    size_t first = text.find('"');
    size_t last = text.rfind('"');

    if (first == string::npos || first == last) {
        throw runtime_error(errorMessage);
    }

    return text.substr(first + 1, last - first - 1);
}

bool isNumber(string text) {
    if (text.empty()) {
        return false;
    }

    for (int i = 0; i < text.length(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }

    return true;
}

void handleEcho(stringstream& ss, FileSystem& fs) {
    string rest;

    getline(ss, rest);

    string text = getQuotedText(rest, "Invalid echo command!");

    size_t last = rest.rfind('"');

    stringstream afterText(rest.substr(last + 1));

    string symbol;
    string fileName;

    afterText >> symbol >> fileName;

    if (fileName == "" || (symbol != ">" && symbol != ">>")) {
        throw runtime_error("Invalid echo command!");
    }

    fs.echo(fileName, text, symbol == ">>");
}

void handleGit(stringstream& ss, Repository& repo, FileSystem& fs) {
    string sub;

    ss >> sub;

    if (sub == "config") {
        string key;
        string rest;

        ss >> key;
        getline(ss, rest);

        string value = getQuotedText(rest, "Invalid config command!");

        if (key == "" || value == "") {
            throw runtime_error("Invalid config command!");
        }

        repo.config(key, value);

        cout << "Configuration saved." << endl;
    }
    else if (sub == "init") {
        repo.init(fs);
    }
    else if (sub == "add") {
        string name;

        ss >> name;

        if (name == "") {
            throw runtime_error("File name cannot be empty!");
        }

        repo.add(name, fs);
    }
    else if (sub == "reset") {
        string name;

        ss >> name;

        if (name == "") {
            throw runtime_error("File name cannot be empty!");
        }

        repo.reset(name, fs);
    }
    else if (sub == "commit") {
        string flag;
        string rest;

        ss >> flag;
        getline(ss, rest);

        if (flag != "-m") {
            throw runtime_error("Invalid commit command!");
        }

        string message = getQuotedText(rest, "Invalid commit command!");

        repo.commit(message, fs);
    }
    else if (sub == "status") {
        repo.status(fs);
    }
    else if (sub == "log") {
        repo.log();
    }
    else if (sub == "branch") {
        string arg;

        ss >> arg;

        if (arg == "-d") {
            string name;

            ss >> name;

            if (name == "") {
                throw runtime_error("Branch name cannot be empty!");
            }

            repo.deleteBranch(name);
        }
        else {
            repo.branch(arg);
        }
    }
    else if (sub == "checkout") {
        string target;

        ss >> target;

        if (target == "") {
            throw runtime_error("Checkout target cannot be empty!");
        }

        if (isNumber(target)) {
            if (target.length() > 9) {
                throw runtime_error("Commit does not exist!");
            }

            repo.checkout(stoi(target), fs);
        }
        else {
            repo.checkout(target, fs);
        }
    }
    else if (sub == "diff") {
        string name;

        ss >> name;

        if (name == "") {
            throw runtime_error("File name cannot be empty!");
        }

        repo.diff(name, fs);
    }
    else if (sub == "merge") {
        string branchName;

        ss >> branchName;

        if (branchName == "") {
            throw runtime_error("Branch name cannot be empty!");
        }

        repo.merge(branchName, fs);
    }
    else {
        throw runtime_error("Invalid git command!");
    }
}

int main() {
    string command;
    Repository repo;
    FileSystem fs;

    while (true) {
        cout << "$ ";

        if (!getline(cin, command)) {
            break;
        }

        stringstream ss(command);
        string action;

        ss >> action;

        try {
            if (action == "exit") {
                cout << "Program ended." << endl;
                break;
            }
            else if (action == "git") {
                handleGit(ss, repo, fs);
            }
            else if (action == "mkdir") {
                string dirName;

                ss >> dirName;

                if (dirName == "") {
                    throw runtime_error("Directory name cannot be empty!");
                }

                fs.mkdir(dirName);
            }
            else if (action == "cd") {
                string path;

                ss >> path;

                if (path == "") {
                    throw runtime_error("Path cannot be empty!");
                }

                fs.cd(path);
            }
            else if (action == "ls") {
                fs.ls();
            }
            else if (action == "pwd") {
                fs.pwd();
            }
            else if (action == "touch") {
                string fileName;

                ss >> fileName;

                if (fileName == "") {
                    throw runtime_error("File name cannot be empty!");
                }

                fs.touch(fileName);
            }
            else if (action == "echo") {
                handleEcho(ss, fs);
            }
            else if (action == "cat") {
                string fileName;

                ss >> fileName;

                if (fileName == "") {
                    throw runtime_error("File name cannot be empty!");
                }

                fs.cat(fileName);
            }
            else if (action == "rm") {
                string fileName;

                ss >> fileName;

                if (fileName == "") {
                    throw runtime_error("File name cannot be empty!");
                }

                fs.rm(fileName);
            }
            else if (action == "") {
                throw runtime_error("Empty command!");
            }
            else {
                throw runtime_error("Invalid command!");
            }
        }
        catch (const exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }

    return 0;
}