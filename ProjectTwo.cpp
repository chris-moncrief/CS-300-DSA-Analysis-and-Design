//============================================================================
// Name        : ProjectTwo.cpp
// Author      : Chris Moncrief, CS-300 DSA: Analysis and Design, 12-11-2026
// Version     : 1.0
// Copyright   : Copyright  2023 SNHU COCE
// Description : Project Two: ABCU Advising Program
//============================================================================

#include <string>
#include <vector>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <cstdlib>

using namespace std;

//============================================================================
// Global definitions visible to all methods and classes
//============================================================================

// Define a structure to hold Course information
struct Course {
    string courseNumber; // Unique course identifier ("CSC1400", "MATH201", etc.)
    string courseName; // Course title identifier ("Large Software Development", "Discrete Mathematics", etc.)
    vector<string> prerequisites; // Course prerequisites before enrollment
};

// Internal structure for tree node, ordered by Course::courseNumber
struct Node {
    Course course;
    Node* left; // Subtree containing course numbers less than current node
    Node* right; // Subtree containing course numbers greater than current node
};

//============================================================================
// Node Creation, Insertion, Search, and Cleanup Functions
//============================================================================

// Create Node Function which allocates and initializes a new BST node
Node* createNode(const Course& course) {
    Node* newNode = new Node;
    newNode->course = course;
    newNode->left = nullptr;
    newNode->right = nullptr;
    return newNode;
}

// Insert Node Function which recursively inserts a course into the BST ordered by courseNumber
Node* insertNode(Node* node, const Course& course) {
    if (node == nullptr) {
        return createNode(course);
    }

    if (course.courseNumber == node->course.courseNumber) {
        return node;
    }
    else if (course.courseNumber < node->course.courseNumber) {
        node->left = insertNode(node->left, course);
    }
    else {
        node->right = insertNode(node->right, course);
    }

    return node;
}

// Search Node Function which searches the BST for a node matching the specified course number
Node* searchNode(Node* node, const string& courseNumber) {
    if (node == nullptr) {
        return nullptr;
    }

    if (courseNumber == node->course.courseNumber) {
        return node;
    }
    else if (courseNumber < node->course.courseNumber) {
        return searchNode(node->left, courseNumber);
    }
    else {
        return searchNode(node->right, courseNumber);
    }
}

// Destroy Tree Function which recursively cleans up all nodes in the BST using post-order traversal
void destroyTree(Node* node) {
    if (node != nullptr) {
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }
}

//============================================================================
// String Formatting, Parsing, and File Validation Functions
//============================================================================

// Trim Whitespace Formatting Function which removes leading and trailing whitespace characters from a string
string trimWhitespace(const string& str) {
    size_t start = 0;
    while (start < str.size() && isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }

    size_t end = str.size();
    while (end > start && isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }

    return str.substr(start, end - start);
}

// Converts user input string to uppercase so the result is case-insensitive
string toUpper(const string& str) {
    string result = str;
    for (char& ch : result) {
        ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    }
    return result;
}

// Checks whether a candidate course code exists in a list of valid course numbers
bool isValidCourseNumber(const vector<string>& validCourses, const string& candidateCode) {
    for (const string& code : validCourses) {
        if (code == candidateCode) {
            return true;
        }
    }
    return false;
}

// Splits a comma-delimited line into individual trimmed tokens which is utilized for the CSV
vector<string> splitAndTrimLine(const string& line) {
    vector<string> cleanedTokens;
    stringstream ss(line);
    string token;

    while (getline(ss, token, ',')) {
        cleanedTokens.push_back(trimWhitespace(token));
    }

    return cleanedTokens;
}

/** 
* validateCourseFile Function opens and validates a course CSV file in two passes before the tree construction
* 
* Pass 1 checks that the file is not empty, contains no blank rows, has at least a course number and course name on every row, and has no duplicate course numbers. 
* Pass 2 verifies that every non-empty prerequisite references an existing course in the file and is not a self-prerequisite. 
*
* */
bool validateCourseFile(const std::string& filePath,
    std::vector<std::string>& outLines,
    std::vector<std::string>& outCourseNumbers) {
    std::ifstream fileStream(filePath);
    if (!fileStream.is_open()) {
        std::cout << "Error: Could not open file " << filePath << "\n";
        return false;
    }

    outLines.clear();
    outCourseNumbers.clear();

    std::string line;
    int lineNumber = 0;


    // Pass 1: Read lines, report and reject empty rows, require and validate courseNumber and courseName, and block duplicates
    while (std::getline(fileStream, line)) {
        ++lineNumber;
        std::string trimmedLine = trimWhitespace(line);

        if (trimmedLine.empty()) {
            std::cout << "Formatting Error on line " << lineNumber
                << ": Empty row(s) are not allowed.\n";
            fileStream.close();
            return false;
        }

        std::vector<std::string> tokens = splitAndTrimLine(trimmedLine);

        if (tokens.size() < 2 || tokens[0].empty() || tokens[1].empty()) {
            std::cout << "Format error on line " << lineNumber
                << ": Each course line must include at least a course number and name.\n";
            fileStream.close();
            return false;
        }

        // Check for duplicate course numbers before adding the course
        if (isValidCourseNumber(outCourseNumbers, tokens[0])) {
            std::cout << "Format error on line " << lineNumber
                << ": Duplicate course number " << tokens[0]
                << " is not allowed.\n";
            fileStream.close();
            return false;
        }

        outCourseNumbers.push_back(tokens[0]);
        outLines.push_back(trimmedLine);
    }

    // Check if the file is empty after reading all lines, reject completely if it is empty
    if (outLines.empty()) {
        cout << "Error: The course file is empty.\n";
        fileStream.close();
        return false;
    }

    fileStream.close();


    // Pass 2: Validate non-empty prerequisites exist in the file and aren't self-referencing
    for (const std::string& validLine : outLines) {
        std::vector<std::string> tokens = splitAndTrimLine(validLine);

        if (tokens.size() > 2) {
            for (size_t i = 2; i < tokens.size(); ++i) {
                const std::string& prerequisiteCode = tokens[i];

                // Skip empty trailing prerequisite columns from trailing commas
                if (prerequisiteCode.empty()) {
                    continue;
                }

                if (prerequisiteCode == tokens[0]) {
                    std::cout << "Format error in course " << tokens[0]
                        << ": Course cannot be a prerequisite for itself.\n";
                    return false;
                }

                if (!isValidCourseNumber(outCourseNumbers, prerequisiteCode)) {
                    std::cout << "Format error in course " << tokens[0]
                        << ": Prerequisite " << prerequisiteCode
                        << " is not a valid course number in the file.\n";
                    return false;
                }
            }
        }
    }

    return true;
}

//============================================================================
// Creating Course and Storing Objects in the Binary Search Tree Data Structure
//============================================================================

// buildCourseFromTokens Function constructs a Course struct from parsed and trimmed CSV tokens
Course buildCourseFromTokens(const std::vector<std::string>& tokens) {
    Course course;
    course.courseNumber = tokens[0]; // Stored courseNumber token
    course.courseName = tokens[1]; // Stored courseName token

    // Tokens[ greater than index 1 are optional prerequisite course numbers
    if (tokens.size() > 2) {
        for (size_t i = 2; i < tokens.size(); ++i) {
            if (!tokens[i].empty()) {
                course.prerequisites.push_back(tokens[i]);
            }
        }
    }

    return course;
}

/*
* Validates a course file and replaces the BST with newly loaded courses. 
* The function builds the replacement tree before freeing the existing tree so invalid or missing files
* leave the previous loaded data intact.
*/
bool loadAndValidateCourses(const string& filePath, Node*& root) {
    vector<string> validLines;
    vector<string> courseNumbers;

    // Validate the entire file before changing the existing tree
    if (!validateCourseFile(filePath, validLines, courseNumbers)) {
        cout << "Cancelling load due to file format errors.\n";
        return false;
    }

    // Build a new tree separately from the existing tree to avoid losing existing data on failure
    Node* newRoot = nullptr;

    for (const string& line : validLines) {
        vector<string> tokens = splitAndTrimLine(line);
        Course course = buildCourseFromTokens(tokens);
        newRoot = insertNode(newRoot, course);
    }

    // Replace the old tree only after the new tree is built successfully, which frees the previous tree
    destroyTree(root);
    root = newRoot;

    cout << "Loaded " << validLines.size() << " courses successfully.\n";
    return true;
}

//============================================================================
// Printing Course Information and Prerequisites Functions
//============================================================================

// Function identifies whether a course number belongs to a target program prefix ("CS" or "MAT") using string::rfind operation
bool isProgramCourse(const string& courseNumber) {
    return (courseNumber.rfind("CS", 0) == 0) || (courseNumber.rfind("MAT", 0) == 0); // returns true if courseNumber starts with valid prefix; false if otherwise
}

// Prints matching program courses in ascending alphanumeric order via in-order traversal
void printSortedProgramCoursesBST(Node* node) {
    if (node != nullptr) {
        printSortedProgramCoursesBST(node->left);
        if (isProgramCourse(node->course.courseNumber)) {
            cout << node->course.courseNumber << ", " << node->course.courseName << "\n";
        }
        printSortedProgramCoursesBST(node->right);
    }
}

// Prints a course's number, title, and prerequisite course details
void printCourseAndPrerequisites(Node* root, const Course& course) {
    cout << course.courseNumber << ", " << course.courseName << "\n";

    if (course.prerequisites.empty()) {
        cout << "Prerequisites: None\n";
    }
    else {
        cout << "Prerequisites:\n";
        for (const string& prerequisiteCode : course.prerequisites) {
            Node* prereqNode = searchNode(root, prerequisiteCode);
            if (prereqNode != nullptr) {
                cout << " - " << prereqNode->course.courseNumber + ", " << prereqNode->course.courseName << "\n";
            }
            else {
                cout << " - " << prerequisiteCode << "\n";
            }
        }
    }
}

// Searches for a course by courseNumber and prints its details if found
void searchCourse(Node* root, const string& courseNumber) {
    Node* matchNode = searchNode(root, courseNumber);

    if (matchNode == nullptr) {
        cout << "Course " << courseNumber << " not found.\n";
        return;
    }

    printCourseAndPrerequisites(root, matchNode->course);
}

//============================================================================
// Memory Cleanup and Menu Function
//============================================================================

// User interactive menu loop for loading and querying courses
void courseMenu(Node*& courseData) {
    bool isDataLoaded = false;
    int choice = 0;
    string filePath = "CS 300 ABCU_Advising_Program_Input.csv";

    // Menu loop continues until the user selects option 9 or exits through EOF
    while (choice != 9) {
        cout << "Menu:\n";
        cout << "  1. Load Courses\n";
        cout << "  2. Print Computer Science Course List (Sorted)\n";
        cout << "  3. Print Course Title & Prerequisites\n";
        cout << "  9. Exit" << endl;
        cout << "Enter choice: ";

        string menuInput;
        
		// If the user input fails, exit the program to avoid an infinite loop or unexpected behavior
        if (!getline(cin, menuInput)) {
            cout << "\nExiting Program.\n";
            break;
        }

        menuInput = trimWhitespace(menuInput);

        // Verify that the entire input contains only digits (Blocks user-input such as "2abc", "qr7s", etc.)
        bool validInput = !menuInput.empty();

        for (char ch : menuInput) {
            if (!isdigit(static_cast<unsigned char>(ch))) {
                validInput = false;
                break;
            }
        }

		// If the input is invalid, prompt the user and continue to the next iteration of the loop
        if (!validInput) {
            cout << "Invalid option. Please enter a number.\n";
            continue;
        }

		// Try to convert the string input to an integer and handle any exceptions that may arise
        try {
            choice = stoi(menuInput);
        }
		// Catch exceptions for invalid input
        catch (const invalid_argument&) {
            cout << "Invalid option. Please enter a number.\n";
            continue;
        }
		// Catch exceptions for out-of-range values
        catch (const out_of_range&) {
            cout << "Invalid option. Number is out of range.\n";
            continue;
        }

        switch (choice) {
        case 1: {
            cout << "Enter course file name (press Enter key to use the default read file): ";
            cout << filePath << "\n> ";

            string inputPath;

			// If the user input fails, exit the program to avoid an infinite loop or unexpected behavior
            if (!getline(cin, inputPath)) {
                cout << "\nExiting Program.\n";
                return;
            }

            inputPath = trimWhitespace(inputPath);

            if (!inputPath.empty()) {
                filePath = inputPath;
            }

            bool successfulLoad = loadAndValidateCourses(filePath, courseData);

            if (successfulLoad) {
                isDataLoaded = true;
            }

            break;
        }
        case 2:
            if (!isDataLoaded) {
                cout << "Error: Please load course data first (Option 1).\n";
            }
            else {
                printSortedProgramCoursesBST(courseData);
            }
            break;
        case 3: {
            if (!isDataLoaded) {
                cout << "Error: Please load course data first (Option 1).\n";
            }
            else {
                cout << "Enter course number: ";
                string targetCourseNumber;

				// If the user input fails, exit the program to avoid an infinite loop or unexpected behavior 
                if (!getline(cin, targetCourseNumber)) {
                    cout << "\nExiting Program.\n";
                    return;
                }

                targetCourseNumber = toUpper(trimWhitespace(targetCourseNumber));
                
                if (targetCourseNumber.empty()) {
                    cout << "Error: Course number cannot be empty.\n";
                }
                else {
                    searchCourse(courseData, targetCourseNumber);
                }
            }
            break;
        }
        case 9:
            cout << "Exiting Program.\n"; 
            cout << "Thank you for using the course planner!\n";
            break;
        default:
            cout << "Invalid option. Please try again.\n";
            break;
        }
    }
}

//============================================================================
// Main() Function
//============================================================================

// Program entry point; initializes the BST, runs the menu, and cleans up memory
int main() {
    Node* root = nullptr;

    courseMenu(root);

    destroyTree(root);
    root = nullptr;
    return 0;
}