#include "Repository.h"
#include <ctime>
#include <algorithm>
#include <utility>

static StagedFile* findFile(vector<StagedFile>& files, string name) {
    for (int i = 0; i < files.size(); i++) {
        if (files[i].fileName == name) {
            return &files[i];
        }
    }

    return nullptr;
}

static bool sameFile(StagedFile* a, StagedFile* b) {
    if (a == nullptr && b == nullptr) {
        return true;
    }

    if (a == nullptr || b == nullptr) {
        return false;
    }

    return a->content == b->content;
}

static bool containsName(vector<string>& names, string name) {
    for (int i = 0; i < names.size(); i++) {
        if (names[i] == name) {
            return true;
        }
    }

    return false;
}

static bool containsId(vector<int>& ids, int id) {
    for (int i = 0; i < ids.size(); i++) {
        if (ids[i] == id) {
            return true;
        }
    }

    return false;
}

static bool startsWith(string text, string prefix) {
    if (text.size() < prefix.size()) {
        return false;
    }

    return text.substr(0, prefix.size()) == prefix;
}

static bool isValidBranchName(string name) {
    if (name.empty()) {
        return false;
    }

    bool onlyDigits = true;

    for (int i = 0; i < name.length(); i++) {
        char c = name[i];

        bool isDigit = c >= '0' && c <= '9';

        if (!((c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z') ||
              isDigit ||
              c == '_' || c == '-' || c == '.')) {
            return false;
        }

        if (isDigit == false) {
            onlyDigits = false;
        }
    }

    return onlyDigits == false;
}

static bool sameLine(bool hasA, string a, bool hasB, string b) {
    if (hasA == false && hasB == false) {
        return true;
    }

    if (hasA == false || hasB == false) {
        return false;
    }

    return a == b;
}

static bool mergeLines(vector<string>& base, vector<string>& ours,
                       vector<string>& theirs, string branchName,
                       vector<string>& result) {
    int length = base.size();

    if (ours.size() > length) {
        length = ours.size();
    }

    if (theirs.size() > length) {
        length = theirs.size();
    }

    bool clean = true;
    result.clear();

    for (int i = 0; i < length; i++) {
        bool hasBase = i < base.size();
        bool hasOurs = i < ours.size();
        bool hasTheirs = i < theirs.size();

        string baseLine = "";
        string ourLine = "";
        string theirLine = "";

        if (hasBase) {
            baseLine = base[i];
        }

        if (hasOurs) {
            ourLine = ours[i];
        }

        if (hasTheirs) {
            theirLine = theirs[i];
        }

        if (sameLine(hasOurs, ourLine, hasTheirs, theirLine)) {
            if (hasOurs) {
                result.push_back(ourLine);
            }
        }
        else if (sameLine(hasOurs, ourLine, hasBase, baseLine)) {
            if (hasTheirs) {
                result.push_back(theirLine);
            }
        }
        else if (sameLine(hasTheirs, theirLine, hasBase, baseLine)) {
            if (hasOurs) {
                result.push_back(ourLine);
            }
        }
        else {
            clean = false;

            result.push_back("<<<<<<< HEAD");

            if (hasOurs) {
                result.push_back(ourLine);
            }

            result.push_back("=======");

            if (hasTheirs) {
                result.push_back(theirLine);
            }

            result.push_back(">>>>>>> " + branchName);
        }
    }

    return clean;
}

Repository::Repository() {
    initialized = false;
    userName = "";
    userEmail = "";
    repoRoot = "";

    nextCommitId = 1;
    headCommitId = 0;

    detachedHead = false;

    mergeInProgress = false;
    mergeTargetId = 0;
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

void Repository::init(FileSystem& fileSystem) {

    if (initialized == true) {
        throw runtime_error("Repository already initialized!");
    }

    initialized = true;
    repoRoot = fileSystem.getCurrentPath();

    stagingArea.clear();
    commits.clear();

    nextCommitId = 1;
    headCommitId = 0;

    branches.clear();

    currentBranchName = "main";

    branches.push_back(Branch("main", 0));
    detachedHead = false;

    mergeInProgress = false;
    mergeTargetId = 0;
    unresolvedFiles.clear();

    cout << "Initialized empty Git repository." << endl;
}

bool Repository::isInsideRepo(string absolutePath) {
    if (absolutePath == repoRoot) {
        return true;
    }

    string prefix = repoRoot;

    if (prefix != "/") {
        prefix += "/";
    }

    return startsWith(absolutePath, prefix);
}

string Repository::toRepoPath(string absolutePath) {
    string prefix = repoRoot;

    if (prefix != "/") {
        prefix += "/";
    }

    if (absolutePath.size() > prefix.size() && startsWith(absolutePath, prefix)) {
        return absolutePath.substr(prefix.size());
    }

    return "";
}

string Repository::toAbsPath(string repoPath) {
    if (repoRoot == "/") {
        return "/" + repoPath;
    }

    return repoRoot + "/" + repoPath;
}

string Repository::makeRepoPath(FileSystem& fileSystem, string name) {
    string repoPath = toRepoPath(fileSystem.getAbsolutePath(name));

    if (repoPath == "") {
        throw runtime_error("File is outside the repository!");
    }

    return repoPath;
}

vector<string> Repository::getWorkspaceFiles(FileSystem& fileSystem) {
    vector<string> all = fileSystem.getAllFilePaths();
    vector<string> result;

    for (int i = 0; i < all.size(); i++) {
        string repoPath = toRepoPath(all[i]);

        if (repoPath != "") {
            result.push_back(repoPath);
        }
    }

    return result;
}

void Repository::stageFile(string repoPath, vector<string> content) {
    for (int i = 0; i < stagingArea.size(); i++) {
        if (stagingArea[i].fileName == repoPath) {
            stagingArea[i].content = content;
            return;
        }
    }

    StagedFile file;

    file.fileName = repoPath;
    file.content = content;

    stagingArea.push_back(file);
}

void Repository::markResolved(string repoPath) {
    for (int i = 0; i < unresolvedFiles.size(); i++) {
        if (unresolvedFiles[i] == repoPath) {
            unresolvedFiles.erase(unresolvedFiles.begin() + i);
            return;
        }
    }
}

void Repository::add(string name, FileSystem& fileSystem) {

    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (name.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    if (name == ".") {
        string currentDir = fileSystem.getCurrentPath();

        if (isInsideRepo(currentDir) == false) {
            throw runtime_error("Current directory is outside the repository!");
        }

        string prefix = toRepoPath(currentDir);

        if (prefix != "") {
            prefix += "/";
        }

        vector<string> workspace = getWorkspaceFiles(fileSystem);

        for (int i = 0; i < workspace.size(); i++) {
            if (startsWith(workspace[i], prefix)) {
                stageFile(workspace[i],
                          fileSystem.getFileContent(toAbsPath(workspace[i])));
            }
        }

        for (int i = stagingArea.size() - 1; i >= 0; i--) {
            if (startsWith(stagingArea[i].fileName, prefix) &&
                fileSystem.fileExists(toAbsPath(stagingArea[i].fileName)) == false) {

                stagingArea.erase(stagingArea.begin() + i);
            }
        }

        for (int i = unresolvedFiles.size() - 1; i >= 0; i--) {
            if (startsWith(unresolvedFiles[i], prefix)) {
                unresolvedFiles.erase(unresolvedFiles.begin() + i);
            }
        }

        cout << "Files added to staging area." << endl;
        return;
    }

    string repoPath = makeRepoPath(fileSystem, name);
    string absolutePath = toAbsPath(repoPath);

    bool alreadyStaged = findFile(stagingArea, repoPath) != nullptr;

    if (fileSystem.fileExists(absolutePath)) {
        stageFile(repoPath, fileSystem.getFileContent(absolutePath));
        markResolved(repoPath);

        if (alreadyStaged) {
            cout << "File updated in staging area." << endl;
        }
        else {
            cout << "File added to staging area." << endl;
        }

        return;
    }

    bool wasUnresolved = false;

    for (int i = 0; i < unresolvedFiles.size(); i++) {
        if (unresolvedFiles[i] == repoPath) {
            wasUnresolved = true;
        }
    }

    if (alreadyStaged == false && wasUnresolved == false) {
        throw runtime_error("File not found!");
    }

    for (int i = 0; i < stagingArea.size(); i++) {
        if (stagingArea[i].fileName == repoPath) {
            stagingArea.erase(stagingArea.begin() + i);
            break;
        }
    }

    markResolved(repoPath);

    cout << "File deletion added to staging area." << endl;
}

vector<StagedFile> Repository::getStagingArea() {
    return stagingArea;
}

string Repository::currentTimeString() {
    time_t currentTime = time(0);

    tm* localTime = localtime(&currentTime);

    char timeBuffer[100];

    strftime(timeBuffer, sizeof(timeBuffer),
             "%Y-%m-%d %H:%M:%S", localTime);

    return string(timeBuffer);
}

void Repository::setCurrentBranchCommit(int commitId) {
    for (int i = 0; i < branches.size(); i++) {
        if (branches[i].getName() == currentBranchName) {
            branches[i].setCommitId(commitId);
            break;
        }
    }
}

void Repository::commit(string message, FileSystem& fileSystem) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (detachedHead == true) {
        throw runtime_error("Cannot commit in detached HEAD state!");
    }

    if (userName.empty() || userEmail.empty()) {
        throw runtime_error("User information is not configured!");
    }

    if (message.empty()) {
        throw runtime_error("Commit message cannot be empty!");
    }

    if (mergeInProgress == true) {
        if (unresolvedFiles.empty() == false) {
            throw runtime_error("You have unresolved conflicts!");
        }

        Commit mergeCommit(
            nextCommitId,
            message,
            userName + " <" + userEmail + ">",
            currentTimeString(),
            headCommitId,
            mergeTargetId,
            stagingArea
        );

        commits.push_back(mergeCommit);

        headCommitId = nextCommitId;
        setCurrentBranchCommit(headCommitId);

        nextCommitId++;

        mergeInProgress = false;
        mergeTargetId = 0;

        cout << "[" << currentBranchName << " " << headCommitId << "] "
             << message << endl;

        return;
    }

    if (hasStagedChanges() == false) {
        if (hasModifiedChanges(fileSystem) || hasUntrackedFiles(fileSystem)) {
            throw runtime_error("no changes added to commit");
        }

        throw runtime_error("nothing to commit, working tree clean");
    }

    int parentId = headCommitId;

    Commit newCommit(
        nextCommitId,
        message,
        userName + " <" + userEmail + ">",
        currentTimeString(),
        parentId,
        stagingArea
    );

    commits.push_back(newCommit);

    headCommitId = nextCommitId;

    setCurrentBranchCommit(headCommitId);

    nextCommitId++;

    cout << "[" << currentBranchName << " " << headCommitId << "] "
         << message << endl;
}

vector<Commit> Repository::getCommits() {
    return commits;
}

int Repository::getHeadCommitId() {
    return headCommitId;
}

void Repository::reset(string name, FileSystem& fileSystem) {

    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (name.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    string repoPath = makeRepoPath(fileSystem, name);

    vector<StagedFile> headSnapshot;

    if (headCommitId != 0) {
        headSnapshot = getCommitSnapshot(headCommitId);
    }

    StagedFile* headFile = findFile(headSnapshot, repoPath);

    if (headFile != nullptr) {
        stageFile(repoPath, headFile->content);

        cout << "File removed from staging area." << endl;
        return;
    }

    for (int i = 0; i < stagingArea.size(); i++) {
        if (stagingArea[i].fileName == repoPath) {
            stagingArea.erase(stagingArea.begin() + i);

            cout << "File removed from staging area." << endl;
            return;
        }
    }

    throw runtime_error("File not found in staging area!");
}

void Repository::status(FileSystem& fileSystem) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (detachedHead == true) {
        cout << "HEAD detached at " << headCommitId << endl;
    }
    else {
        cout << "On branch " << currentBranchName << endl;
    }

    vector<StagedFile> headSnapshot;

    if (headCommitId != 0) {
        headSnapshot = getCommitSnapshot(headCommitId);
    }

    vector<pair<string, string> > staged;

    for (int i = 0; i < stagingArea.size(); i++) {
        StagedFile* oldFile = findFile(headSnapshot, stagingArea[i].fileName);

        if (oldFile == nullptr) {
            staged.push_back(make_pair(stagingArea[i].fileName, string("new file")));
        }
        else if (oldFile->content != stagingArea[i].content) {
            staged.push_back(make_pair(stagingArea[i].fileName, string("modified")));
        }
    }

    for (int i = 0; i < headSnapshot.size(); i++) {
        if (findFile(stagingArea, headSnapshot[i].fileName) == nullptr) {
            staged.push_back(make_pair(headSnapshot[i].fileName, string("deleted")));
        }
    }

    vector<pair<string, string> > notStaged;

    for (int i = 0; i < stagingArea.size(); i++) {
        string absolutePath = toAbsPath(stagingArea[i].fileName);

        if (fileSystem.fileExists(absolutePath) == false) {
            notStaged.push_back(make_pair(stagingArea[i].fileName, string("deleted")));
        }
        else if (fileSystem.getFileContent(absolutePath) != stagingArea[i].content) {
            notStaged.push_back(make_pair(stagingArea[i].fileName, string("modified")));
        }
    }

    vector<string> untracked;
    vector<string> workspaceNames = getWorkspaceFiles(fileSystem);

    for (int i = 0; i < workspaceNames.size(); i++) {
        if (findFile(stagingArea, workspaceNames[i]) == nullptr) {
            untracked.push_back(workspaceNames[i]);
        }
    }

    sort(staged.begin(), staged.end());
    sort(notStaged.begin(), notStaged.end());
    sort(untracked.begin(), untracked.end());

    if (staged.empty() && notStaged.empty() && untracked.empty()) {
        cout << "nothing to commit, working tree clean" << endl;
        return;
    }

    if (staged.empty() == false) {
        cout << endl;
        cout << "Staged changes:" << endl;

        for (int i = 0; i < staged.size(); i++) {
            cout << "    " << staged[i].second << ": "
                 << staged[i].first << endl;
        }
    }

    if (notStaged.empty() == false) {
        cout << endl;
        cout << "Modified (not staged):" << endl;

        for (int i = 0; i < notStaged.size(); i++) {
            cout << "    " << notStaged[i].second << ": "
                 << notStaged[i].first << endl;
        }
    }

    if (untracked.empty() == false) {
        cout << endl;
        cout << "Untracked files:" << endl;

        for (int i = 0; i < untracked.size(); i++) {
            cout << "    " << untracked[i] << endl;
        }
    }
}

void Repository::log() {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (headCommitId == 0) {
        throw runtime_error("No commits yet!");
    }

    vector<int> ids = getAncestors(headCommitId);
    sort(ids.begin(), ids.end());

    bool first = true;

    for (int k = ids.size() - 1; k >= 0; k--) {
        for (int i = 0; i < commits.size(); i++) {
            if (commits[i].getId() == ids[k]) {
                if (first == false) {
                    cout << endl;
                }

                first = false;

                cout << "commit " << commits[i].getId() << endl;
                cout << "Author: " << commits[i].getAuthor() << endl;
                cout << "Date: " << commits[i].getTimestamp() << endl;
                cout << endl;
                cout << "    " << commits[i].getMessage() << endl;

                break;
            }
        }
    }
}

void Repository::branch(string name) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (name == "") {
        vector<string> names;

        for (int i = 0; i < branches.size(); i++) {
            names.push_back(branches[i].getName());
        }

        sort(names.begin(), names.end());

        for (int i = 0; i < names.size(); i++) {
            if (detachedHead == false && names[i] == currentBranchName) {
                cout << "* ";
            }
            else {
                cout << "  ";
            }

            cout << names[i] << endl;
        }

        return;
    }

    if (commits.empty()) {
        throw runtime_error("No commits yet!");
    }

    if (isValidBranchName(name) == false) {
        throw runtime_error("Invalid branch name!");
    }

    for (int i = 0; i < branches.size(); i++) {
        if (branches[i].getName() == name) {
            throw runtime_error("Branch already exists!");
        }
    }

    branches.push_back(Branch(name, headCommitId));

    cout << "Branch " << name << " created." << endl;
}

void Repository::deleteBranch(string name) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (name.empty()) {
        throw runtime_error("Branch name cannot be empty!");
    }

    for (int i = 0; i < branches.size(); i++) {
        if (branches[i].getName() == name) {
            if (detachedHead == false && name == currentBranchName) {
                throw runtime_error("Cannot delete the current branch!");
            }

            branches.erase(branches.begin() + i);

            cout << "Deleted branch " << name << "." << endl;
            return;
        }
    }

    throw runtime_error("Branch does not exist!");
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
        string absolutePath = toAbsPath(stagingArea[i].fileName);

        if (fileSystem.fileExists(absolutePath) == false) {
            return true;
        }

        if (fileSystem.getFileContent(absolutePath) != stagingArea[i].content) {
            return true;
        }
    }

    return false;
}

bool Repository::hasUntrackedFiles(FileSystem& fileSystem) {
    vector<string> workspaceNames = getWorkspaceFiles(fileSystem);

    for (int i = 0; i < workspaceNames.size(); i++) {
        if (findFile(stagingArea, workspaceNames[i]) == nullptr) {
            return true;
        }
    }

    return false;
}

bool Repository::hasUntrackedConflict(FileSystem& fileSystem, vector<StagedFile> targetSnapshot) {
    vector<string> workspaceNames = getWorkspaceFiles(fileSystem);

    for (int i = 0; i < workspaceNames.size(); i++) {
        if (findFile(stagingArea, workspaceNames[i]) == nullptr &&
            findFile(targetSnapshot, workspaceNames[i]) != nullptr) {

            return true;
        }
    }

    return false;
}

void Repository::restoreSnapshot(FileSystem& fileSystem, vector<StagedFile> targetSnapshot) {
    for (int i = 0; i < stagingArea.size(); i++) {
        if (findFile(targetSnapshot, stagingArea[i].fileName) == nullptr) {
            fileSystem.removeFile(toAbsPath(stagingArea[i].fileName));
        }
    }

    for (int i = 0; i < targetSnapshot.size(); i++) {
        fileSystem.setFileContent(
            toAbsPath(targetSnapshot[i].fileName),
            targetSnapshot[i].content
        );
    }

    stagingArea = targetSnapshot;
}

void Repository::checkout(string branchName, FileSystem& fileSystem) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (mergeInProgress == true) {
        throw runtime_error("Merge in progress! Resolve conflicts and commit first.");
    }

    if (branchName == "") {
        throw runtime_error("Branch name cannot be empty!");
    }

    if (detachedHead == false && branchName == currentBranchName) {
        cout << "Already on '" << branchName << "'" << endl;
        return;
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

    if (hasStagedChanges()) {
        throw runtime_error("You have staged changes!");
    }

    if (hasModifiedChanges(fileSystem)) {
        throw runtime_error("You have modified files!");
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

    if (mergeInProgress == true) {
        throw runtime_error("Merge in progress! Resolve conflicts and commit first.");
    }

    if (commitId <= 0) {
        throw runtime_error("Invalid commit ID!");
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

    if (hasStagedChanges()) {
        throw runtime_error("You have staged changes!");
    }

    if (hasModifiedChanges(fileSystem)) {
        throw runtime_error("You have modified files!");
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

void Repository::diff(string name, FileSystem& fileSystem) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (name.empty()) {
        throw runtime_error("File name cannot be empty!");
    }

    string repoPath = makeRepoPath(fileSystem, name);

    vector<string> newLines = fileSystem.getFileContent(toAbsPath(repoPath));

    StagedFile* stagedFile = findFile(stagingArea, repoPath);

    if (stagedFile == nullptr) {
        throw runtime_error("File is not staged!");
    }

    vector<string> oldLines = stagedFile->content;

    int n = oldLines.size();
    int m = newLines.size();
    int length = n;

    if (m > length) {
        length = m;
    }

    for (int i = 0; i < length; i++) {
        if (i < n && i < m) {
            if (oldLines[i] != newLines[i]) {
                cout << "Line " << i + 1 << ":" << endl;
                cout << "- " << oldLines[i] << endl;
                cout << "+ " << newLines[i] << endl;
            }
        }
        else if (i < m) {
            cout << "Line " << i + 1 << ":" << endl;
            cout << "+ " << newLines[i] << endl;
        }
        else {
            cout << "Line " << i + 1 << ":" << endl;
            cout << "- " << oldLines[i] << endl;
        }
    }
}

vector<int> Repository::getAncestors(int commitId) {
    vector<int> result;
    vector<int> toVisit;

    toVisit.push_back(commitId);

    while (toVisit.empty() == false) {
        int id = toVisit.back();
        toVisit.pop_back();

        if (id == 0 || containsId(result, id)) {
            continue;
        }

        result.push_back(id);

        for (int i = 0; i < commits.size(); i++) {
            if (commits[i].getId() == id) {
                toVisit.push_back(commits[i].getParentId());
                toVisit.push_back(commits[i].getSecondParentId());
                break;
            }
        }
    }

    return result;
}

void Repository::merge(string branchName, FileSystem& fileSystem) {
    if (initialized == false) {
        throw runtime_error("Repository is not initialized!");
    }

    if (mergeInProgress == true) {
        throw runtime_error("Merge in progress! Resolve conflicts and commit first.");
    }

    if (branchName == "") {
        throw runtime_error("Branch name cannot be empty!");
    }

    int targetId = -1;
    bool found = false;

    for (int i = 0; i < branches.size(); i++) {
        if (branches[i].getName() == branchName) {
            targetId = branches[i].getCommitId();
            found = true;
            break;
        }
    }

    if (found == false) {
        throw runtime_error("Branch does not exist!");
    }

    if (detachedHead == true) {
        throw runtime_error("Cannot merge in detached HEAD state!");
    }

    if (hasStagedChanges() || hasModifiedChanges(fileSystem)) {
        throw runtime_error("You have uncommitted changes!");
    }

    int currentId = headCommitId;

    vector<int> currentAncestors = getAncestors(currentId);
    vector<int> targetAncestors = getAncestors(targetId);

    if (targetId == 0 || containsId(currentAncestors, targetId)) {
        cout << "Already up to date" << endl;
        return;
    }

    vector<StagedFile> targetSnapshot = getCommitSnapshot(targetId);

    if (currentId == 0 || containsId(targetAncestors, currentId)) {
        if (hasUntrackedConflict(fileSystem, targetSnapshot)) {
            throw runtime_error("Untracked files would be overwritten!");
        }

        restoreSnapshot(fileSystem, targetSnapshot);

        headCommitId = targetId;
        setCurrentBranchCommit(targetId);

        cout << "Fast-forward" << endl;
        return;
    }

    if (userName.empty() || userEmail.empty()) {
        throw runtime_error("User information is not configured!");
    }

    int baseId = 0;

    for (int i = 0; i < currentAncestors.size(); i++) {
        if (containsId(targetAncestors, currentAncestors[i]) &&
            currentAncestors[i] > baseId) {

            baseId = currentAncestors[i];
        }
    }

    vector<StagedFile> baseSnapshot;

    if (baseId != 0) {
        baseSnapshot = getCommitSnapshot(baseId);
    }

    vector<StagedFile> ourSnapshot = stagingArea;

    vector<string> names;

    for (int i = 0; i < ourSnapshot.size(); i++) {
        if (containsName(names, ourSnapshot[i].fileName) == false) {
            names.push_back(ourSnapshot[i].fileName);
        }
    }

    for (int i = 0; i < targetSnapshot.size(); i++) {
        if (containsName(names, targetSnapshot[i].fileName) == false) {
            names.push_back(targetSnapshot[i].fileName);
        }
    }

    for (int i = 0; i < baseSnapshot.size(); i++) {
        if (containsName(names, baseSnapshot[i].fileName) == false) {
            names.push_back(baseSnapshot[i].fileName);
        }
    }

    sort(names.begin(), names.end());

    vector<StagedFile> newStaging;
    vector<StagedFile> conflictFiles;
    vector<string> conflictMessages;
    vector<string> conflictNames;

    for (int i = 0; i < names.size(); i++) {
        StagedFile* ours = findFile(ourSnapshot, names[i]);
        StagedFile* theirs = findFile(targetSnapshot, names[i]);
        StagedFile* base = findFile(baseSnapshot, names[i]);

        if (sameFile(ours, theirs)) {
            if (ours != nullptr) {
                newStaging.push_back(*ours);
            }
            continue;
        }

        if (sameFile(ours, base)) {
            if (theirs != nullptr) {
                newStaging.push_back(*theirs);
            }
            continue;
        }

        if (sameFile(theirs, base)) {
            if (ours != nullptr) {
                newStaging.push_back(*ours);
            }
            continue;
        }

        if (ours == nullptr || theirs == nullptr) {
            conflictMessages.push_back("CONFLICT (modify/delete): " + names[i]);
            conflictNames.push_back(names[i]);

            if (ours != nullptr) {
                newStaging.push_back(*ours);
            }
            else {
                conflictFiles.push_back(*theirs);
            }

            continue;
        }

        vector<string> baseLines;

        if (base != nullptr) {
            baseLines = base->content;
        }

        vector<string> mergedLines;

        bool clean = mergeLines(baseLines, ours->content, theirs->content,
                                branchName, mergedLines);

        StagedFile mergedFile;
        mergedFile.fileName = names[i];
        mergedFile.content = mergedLines;

        if (clean) {
            newStaging.push_back(mergedFile);
        }
        else {
            newStaging.push_back(*ours);
            conflictFiles.push_back(mergedFile);
            conflictMessages.push_back("CONFLICT (content): Merge conflict in " + names[i]);
            conflictNames.push_back(names[i]);
        }
    }

    vector<StagedFile> filesToWrite = newStaging;

    for (int i = 0; i < conflictFiles.size(); i++) {
        filesToWrite.push_back(conflictFiles[i]);
    }

    if (hasUntrackedConflict(fileSystem, filesToWrite)) {
        throw runtime_error("Untracked files would be overwritten!");
    }

    restoreSnapshot(fileSystem, newStaging);

    for (int i = 0; i < conflictFiles.size(); i++) {
        fileSystem.setFileContent(
            toAbsPath(conflictFiles[i].fileName),
            conflictFiles[i].content
        );
    }

    if (conflictMessages.empty() == false) {
        for (int i = 0; i < conflictMessages.size(); i++) {
            cout << conflictMessages[i] << endl;
        }

        cout << "Automatic merge failed; fix conflicts and then commit the result." << endl;

        mergeInProgress = true;
        mergeTargetId = targetId;
        unresolvedFiles = conflictNames;

        return;
    }

    string mergeMessage = "Merge branch '" + branchName + "' into " + currentBranchName;

    Commit mergeCommit(
        nextCommitId,
        mergeMessage,
        userName + " <" + userEmail + ">",
        currentTimeString(),
        currentId,
        targetId,
        newStaging
    );

    commits.push_back(mergeCommit);

    headCommitId = nextCommitId;
    setCurrentBranchCommit(headCommitId);

    nextCommitId++;

    cout << "[" << currentBranchName << " " << headCommitId << "] "
         << mergeMessage << endl;
}