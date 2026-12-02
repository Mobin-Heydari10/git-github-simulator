#include <iostream>
#include <sstream>
#include <string>
#include <stdexcept>
#include "Repository.h"
#include "FileSystem.h"

using namespace std;

int main() {
    string command;
    Repository repo;
    FileSystem fs;

    while (true) {
        cout << "$ ";
        getline(cin, command);
        stringstream ss(command);
        string action;

        ss >> action;

        try {
            if (action == "exit") {
                cout << "Program ended." << endl;
                break;
            }
            else if (action == "config") {
                string key;
                string value;

                ss >> key;
                getline(ss, value);

                if (key == "" || value == "") {
                    throw runtime_error("Invalid config command!");
                }

                if (value[0] == ' ') {
                    value.erase(0, 1);
                }

                repo.config(key, value);

                cout << "Configuration saved." << endl;
            }
            else if (action == "init") {
                repo.init();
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
                string fileName;
                string content;

                ss >> fileName;
                getline(ss, content);

                if (fileName == "" || content == "") {
                    throw runtime_error("Invalid echo command!");
                }

                if (content[0] == ' ') {
                    content.erase(0, 1);
                }

                fs.echo(fileName, content);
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
            else if (action == "add") {
                string fileName;

                ss >> fileName;

                if (fileName == "") {
                    throw runtime_error("File name cannot be empty!");
                }

                vector<string> content = fs.getFileContent(fileName);

                repo.add(fileName, content);
            }
            else if (action == "reset") {
                string fileName;

                ss >> fileName;

                if (fileName == "") {
                    throw runtime_error("File name cannot be empty!");
                }

                repo.reset(fileName);
            }
            else if (action == "commit") {
                string message;

                getline(ss, message);

                if (message.empty()) {
                    throw runtime_error("Commit message cannot be empty!");
                }

                if (message[0] == ' ') {
                    message.erase(0, 1);
                }

                repo.commit(message);
            }
            else if (action == "log") {
                repo.log();
            }
            else if (action == "status") {
                repo.status();
            }
            else if (action == "branch") {
                string branchName;

                ss >> branchName;

                repo.branch(branchName);
            }
            else if (action == "checkout") {
                string target;

                ss >> target;

                if (target == "") {
                    throw runtime_error("Checkout target cannot be empty!");
                }

                if (target[0] >= '0' && target[0] <= '9') {
                    int commitId = stoi(target);
                    repo.checkout(commitId, fs);
                }
                else {
                    repo.checkout(target, fs);
                }
            }
            else if (action == "hello") {
                cout << "Hello!" << endl;
            }
            else if (action == "test") {
                cout << "Test successful!" << endl;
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