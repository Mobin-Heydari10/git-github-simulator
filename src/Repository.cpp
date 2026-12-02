#include "Repository.h"
#include <ctime>

Repository::Repository() {
    initialized = false;
    userName = "";
    userEmail = "";

    nextCommitId = 1;
    headCommitId = 0;

    detachedHead = false;
}

void Repository::config(string key, string value) {

    if (key == "user.name") {
        userName = value;
    }

    else if (key == "user.email") {
        userEmail = value;
    }

    else {
        throw runtime_error("Invalid config key!");
    }
}

string Repository::getUserName() {
    return userName;
}

string Repository::getUserEmail() {
    return userEmail;
}
void Repository::init() {

    if (initialized == true) {
        throw runtime_error("Repository already initialized!");
    }

    initialized = true;

    stagingArea.clear();
    commits.clear();

    nextCommitId=1;
    headCommitId=0;

    branches.clear();

    currentBranchName = "main";

    branches.push_back(Branch("main", 0));
    detachedHead = false;

    cout << "Initialized empty Git repository." << endl;
}
void Repository::add(string fileName, vector<string> content) {

    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (fileName.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    for (int i = 0; i < stagingArea.size(); i++) {

        if (stagingArea[i].fileName == fileName) {

            stagingArea[i].content = content;

            cout << "File updated in staging area." << endl;

            return;
        }
    }

    StagedFile file;

    file.fileName = fileName;
    file.content = content;

    stagingArea.push_back(file);

    cout << "File added to staging area." << endl;
}

vector<StagedFile> Repository::getStagingArea() {
    return stagingArea;
}

void Repository::commit(string message) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (userName.empty() || userEmail.empty()) {
        throw runtime_error("User information is not configured!");
    }

    if (message.empty()) {
        throw runtime_error("Commit message cannot be empty!");
    }

    if (stagingArea.empty()) {
        throw runtime_error("Nothing to commit!");
    }

    if (commits.size() > 0) {
        vector<StagedFile> lastSnapshot =
            commits[commits.size() - 1].getSnapshot();

        bool same = true;

        if (stagingArea.size() != lastSnapshot.size()) {
            same = false;
        }

        if (same == true) {
            for (int i = 0; i < stagingArea.size(); i++) {
                if (stagingArea[i].fileName !=
                    lastSnapshot[i].fileName) {

                    same = false;
                    break;
                }

                if (stagingArea[i].content !=
                    lastSnapshot[i].content) {

                    same = false;
                    break;
                }
            }
        }

        if (same == true) {
            throw runtime_error("Nothing to commit!");
        }
    }

    time_t currentTime = time(0);

    tm* localTime = localtime(&currentTime);

    char timeBuffer[100];

    strftime(timeBuffer, sizeof(timeBuffer),
             "%Y-%m-%d %H:%M:%S", localTime);

    string commitTime = timeBuffer;

    int parentId = headCommitId;

    Commit newCommit(
        nextCommitId,
        message,
        userName + " <" + userEmail + ">",
        commitTime,
        parentId,
        stagingArea
    );

    commits.push_back(newCommit);

    headCommitId = nextCommitId;

    if (detachedHead == false) {
        for (int i = 0; i < branches.size(); i++) {
            if (branches[i].getName() == currentBranchName) {
                branches[i].setCommitId(headCommitId);
                break;
            }
        }
    }

    nextCommitId++;

    cout << "[" << headCommitId << "] "
         << message << endl;

    cout << "Commit created successfully." << endl;
}

vector<Commit> Repository::getCommits() {
    return commits;
}

int Repository::getHeadCommitId() {
    return headCommitId;
}

void Repository::reset(string fileName) {

    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (fileName.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    for (int i = 0; i < stagingArea.size(); i++) {

        if (stagingArea[i].fileName == fileName) {

            stagingArea.erase(stagingArea.begin() + i);

            cout << "File removed from staging area." << endl;

            return;
        }
    }

    throw runtime_error("File not found in staging area!");
}
void Repository::status() {
    if (detachedHead == true) {
        cout << "HEAD detached at " << headCommitId << endl;
    }
    else {
        cout << "On branch " << currentBranchName << endl;
    }

    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    cout << "Repository status" << endl;
    cout << "-----------------" << endl;

    if (commits.empty()) {
        cout << "No commits yet." << endl;
    }
    else {
        cout << "Current branch: " << currentBranchName << endl;
        cout << "HEAD commit: " << headCommitId << endl;
    }

    cout << endl;
    cout << "Staged files:" << endl;

    if (stagingArea.empty()) {
        cout << "No staged files." << endl;
        return;
    }

    if (commits.empty()) {
        for (int i = 0; i < stagingArea.size(); i++) {
            cout << "New file: "
                 << stagingArea[i].fileName << endl;
        }
    }
    else {
        vector<StagedFile> lastSnapshot =
            commits[commits.size() - 1].getSnapshot();

        for (int i = 0; i < stagingArea.size(); i++) {
            bool found = false;

            for (int j = 0; j < lastSnapshot.size(); j++) {
                if (stagingArea[i].fileName ==
                    lastSnapshot[j].fileName) {

                    found = true;

                    if (stagingArea[i].content !=
                        lastSnapshot[j].content) {

                        cout << "Modified: "
                             << stagingArea[i].fileName << endl;
                    }

                    break;
                }
            }

            if (found == false) {
                cout << "New file: "
                     << stagingArea[i].fileName << endl;
            }
        }
    }
}
void Repository::log() {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (commits.empty()) {
        cout << "No commits yet." << endl;
        return;
    }

    cout << "Commit history" << endl;
    cout << "--------------" << endl;

    for (int i = commits.size() - 1; i >= 0; i--) {
        cout << endl;

        cout << "Commit ID: "
             << commits[i].getId() << endl;

        cout << "Message: "
             << commits[i].getMessage() << endl;

        cout << "Author: "
             << commits[i].getAuthor() << endl;

        cout << "Date: "
             << commits[i].getTimestamp() << endl;

        cout << "Parent ID: "
             << commits[i].getParentId() << endl;

        cout << "-----------------" << endl;
    }
}

void Repository::branch(string name) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (name == "") {
        cout << "Branches:" << endl;

        for (int i = 0; i < branches.size(); i++) {
            if (branches[i].getName() == currentBranchName) {
                cout << "* ";
            }
            else {
                cout << "  ";
            }

            cout << branches[i].getName()
                 << " (commit "
                 << branches[i].getCommitId()
                 << ")" << endl;
        }

        return;
    }

    for (int i = 0; i < branches.size(); i++) {
        if (branches[i].getName() == name) {
            throw runtime_error("Branch already exists!");
        }
    }

    branches.push_back(Branch(name, headCommitId));

    cout << "Branch " << name << " created." << endl;
}

vector<Branch> Repository::getBranches() {
    return branches;
}

vector<StagedFile> Repository::getCommitSnapshot(int commitId) {
    for (int i = 0; i < commits.size(); i++) {
        if (commits[i].getId() == commitId) {
            return commits[i].getSnapshot();
        }
    }

    throw runtime_error("Commit does not exist!");
}

bool Repository::hasStagedChanges() {
    vector<StagedFile> lastSnapshot;

    if (headCommitId != 0) {
        lastSnapshot = getCommitSnapshot(headCommitId);
    }

    if (stagingArea.size() != lastSnapshot.size()) {
        return true;
    }

    for (int i = 0; i < stagingArea.size(); i++) {
        bool found = false;

        for (int j = 0; j < lastSnapshot.size(); j++) {
            if (stagingArea[i].fileName == lastSnapshot[j].fileName) {
                found = true;

                if (stagingArea[i].content != lastSnapshot[j].content) {
                    return true;
                }

                break;
            }
        }

        if (found == false) {
            return true;
        }
    }

    return false;
}

bool Repository::hasModifiedChanges(FileSystem& fileSystem) {
    for (int i = 0; i < stagingArea.size(); i++) {
        try {
            vector<string> currentContent =
                fileSystem.getFileContent(stagingArea[i].fileName);

            if (currentContent != stagingArea[i].content) {
                return true;
            }
        }
        catch (runtime_error& e) {
            return true;
        }
    }

    return false;
}

bool Repository::hasUntrackedConflict(FileSystem& fileSystem, vector<StagedFile> targetSnapshot) {
    vector<string> fileNames = fileSystem.getFileNames();

    for (int i = 0; i < fileNames.size(); i++) {
        bool tracked = false;

        for (int j = 0; j < stagingArea.size(); j++) {
            if (fileNames[i] == stagingArea[j].fileName) {
                tracked = true;
                break;
            }
        }

        if (tracked == false) {
            for (int j = 0; j < targetSnapshot.size(); j++) {
                if (fileNames[i] == targetSnapshot[j].fileName) {
                    return true;
                }
            }
        }
    }

    return false;
}

void Repository::restoreSnapshot(FileSystem& fileSystem, vector<StagedFile> targetSnapshot) {
    for (int i = 0; i < stagingArea.size(); i++) {
        bool found = false;

        for (int j = 0; j < targetSnapshot.size(); j++) {
            if (stagingArea[i].fileName == targetSnapshot[j].fileName) {
                found = true;
                break;
            }
        }

        if (found == false) {
            fileSystem.rm(stagingArea[i].fileName);
        }
    }

    for (int i = 0; i < targetSnapshot.size(); i++) {
        fileSystem.setFileContent(
            targetSnapshot[i].fileName,
            targetSnapshot[i].content
        );
    }

    stagingArea = targetSnapshot;
}

void Repository::checkout(string branchName, FileSystem& fileSystem) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (branchName == "") {
        throw runtime_error("Branch name cannot be empty!");
    }

    if (branchName == currentBranchName) {
        cout << "Already on branch " << branchName << endl;
        return;
    }

    if (hasStagedChanges()) {
        throw runtime_error("You have staged changes!");
    }

    if (hasModifiedChanges(fileSystem)) {
        throw runtime_error("You have modified files!");
    }

    int targetCommitId = -1;
    bool found = false;

    for (int i = 0; i < branches.size(); i++) {
        if (branches[i].getName() == branchName) {
            targetCommitId = branches[i].getCommitId();
            found = true;
            break;
        }
    }

    if (found == false) {
        throw runtime_error("Branch does not exist!");
    }

    vector<StagedFile> targetSnapshot;

    if (targetCommitId != 0) {
        targetSnapshot = getCommitSnapshot(targetCommitId);
    }

    if (hasUntrackedConflict(fileSystem, targetSnapshot)) {
        throw runtime_error("Untracked files would be overwritten!");
    }

    restoreSnapshot(fileSystem, targetSnapshot);

    headCommitId = targetCommitId;
    currentBranchName = branchName;
    detachedHead = false;

    cout << "Switched to branch " << branchName << endl;
}

void Repository::checkout(int commitId, FileSystem& fileSystem) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (commitId <= 0) {
        throw runtime_error("Invalid commit ID!");
    }

    if (hasStagedChanges()) {
        throw runtime_error("You have staged changes!");
    }

    if (hasModifiedChanges(fileSystem)) {
        throw runtime_error("You have modified files!");
    }

    bool found = false;

    for (int i = 0; i < commits.size(); i++) {
        if (commits[i].getId() == commitId) {
            found = true;
            break;
        }
    }

    if (found == false) {
        throw runtime_error("Commit does not exist!");
    }

    vector<StagedFile> targetSnapshot = getCommitSnapshot(commitId);

    if (hasUntrackedConflict(fileSystem, targetSnapshot)) {
        throw runtime_error("Untracked files would be overwritten!");
    }

    restoreSnapshot(fileSystem, targetSnapshot);

    headCommitId = commitId;
    detachedHead = true;

    cout << "HEAD is now at commit " << commitId << endl;
}