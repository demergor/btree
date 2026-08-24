/* Part of SS2026-051024-1 ADS1
   University of Vienna
   Author: Sagar Kale.
   Test code generated with the help of ChatGPT 4o (OpenAI), 2025.

   NOTE: THE MAIN PURPOSE OF THIS CODE IS DEMONSTRATION OF
   DATA STRUCTURE CONCEPTS. THIS CODE MAY NOT NECESSARILY SHOW BEST SOFTWARE
   ENGINEERING PRACTICES!
*/

#include "BTree.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

// Class to represent an operation
class Operation {
public:
  std::string type; // "i" for insert, "s" for search, "d" for delete
  int value;        // Value for the operation
  int expected;     // Expected output

  Operation(const std::string &type, int value, int expected)
      : type(type), value(value), expected(expected) {}
};

// Class to represent a test file
class TestFile {
public:
  size_t t_min;
  size_t t_max;
  std::vector<Operation> operations;

  TestFile(const std::string &file_name) {
    std::ifstream file(file_name);
    if (!file.is_open()) {
      std::cerr << "Failed to open file: " << file_name << std::endl;
      return;
    }

    file >> t_min >> t_max;

    std::string operation;
    int value, expected;
    while (file >> operation >> value >> expected) {
      operations.emplace_back(operation, value, expected);
    }

    file.close();
  }

  bool run_test(bool verbose) const {
    BTree btree{t_min, t_max};
    for (const auto &op : operations) {
      int actual;
      if (op.type == "i") {
        actual = btree.insert(op.value);
        if (verbose)
          std::cout << "Insert " << op.value << " result = " << actual
                    << " expected = " << op.expected << std::endl;
      } else if (op.type == "s") {
        actual = btree.search(op.value);
        if (verbose)
          std::cout << "Search " << op.value << " result = " << actual
                    << " expected = " << op.expected << std::endl;
      } else if (op.type == "d") {
        actual = btree.remove(op.value);
        if (verbose)
          std::cout << "Remove " << op.value << " result = " << actual
                    << " expected = " << op.expected << std::endl;
      } else {
        std::cerr << "Error: Unknown operation " << op.type << std::endl;
        continue;
      }
      if (actual != op.expected) {
        if (verbose) {
          assert(actual == op.expected);
        } else {
          return false;
        }
      }
    }
    return true;
  }
};

int main() {
  bool verbose{false};
  int nfiles{0};
  int nfails{0};
  std::cin >> verbose >> nfiles;
  for (int i = 0; i < nfiles; ++i) {
    std::string file_name = "test_0" + std::to_string(i) + ".txt";
    if (std::filesystem::exists(file_name)) {
      TestFile test_file(file_name);
      std::cout << "Running test: " << file_name << std::endl;
      if (test_file.run_test(verbose)) {
        std::cout << "Test " << file_name << " passed!" << std::endl;
      } else {
        ++nfails;
        std::cerr << "Test " << file_name << " failed!!" << std::endl;
      }
    } else {
      std::cout << "test_0" + std::to_string(i) + ".txt" << "not found!" << std::endl;
    }
  }
  if (nfails == 0) {
    std::cout << "All tests passed!" << std::endl;
  } else {
    std::cout << "Tests failure: " << nfails << " tests failed." << std::endl;
  }

  return 0;
}
