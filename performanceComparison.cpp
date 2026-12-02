

#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cstdint>
#include <chrono>
#include "src/Btree_draft.h"
using namespace std;
namespace fs = filesystem;

struct FileLexicon {
  uintmax_t size_of_file;//file size in bytes
  string path_of_file; // file location
};

int main() {//just like the main, a string is created for the input(user provides file path of the dataset to be checked on). Afterwhich will be the validator(when passed, it continues)
	string pathInput;
	cout << "Please enter the path to the dataset:" << endl;
	getline(cin, pathInput);
    fs::path dataset_path = fs::path(pathInput);
    
	if (!fs::exists(dataset_path) || !fs::is_directory(dataset_path)) {
        cerr << "Error: The provided path does not exist or is invalid." << endl;
        return 1;
    }

    vector<FileLexicon> records;

    for (const auto& entry : fs::directory_iterator(dataset_path)) {
      if (!entry.is_regular_file()) {
        continue;
      }
      error_code errorCode;
      uintmax_t size = fs::file_size(entry.path(), errorCode);

      if (errorCode) {
        continue;
      }
      records.push_back({size, entry.path().string()});//adds the records from the vector established prior
    }
  cout << endl << "Files collected from dataset: " << records.size() << endl;//shows the # number of collected files

  double Isabelle_Btree_totalMS = 0;//B tree insertion runtimes
  double Gabriel_hash_totalMS = 0;  //hash map insertion runtimes

  const int trials = 10; // benchmark repetitions

  for (int run = 1; run <= trials; run++) {//loops 10x
    Btree_draft bt;
    auto BtreeBeginning = chrono::steady_clock::now();//  starts the time

    for (const auto& file : records) {//inserting the records in Btree
      bt.insert(file.size_of_file, file.path_of_file);
    }
    auto BtreeEnding = chrono::steady_clock::now();//immediately captures the time when all insertions are done

    double BtreeMS = chrono::duration<double, milli> (BtreeEnding - BtreeBeginning).count();  //  converts to milliseconds and calculates the elapsed duration

    Isabelle_Btree_totalMS += BtreeMS; //running total iteration

    unordered_map<uintmax_t, vector<string>> groups_of_hashes; //starts the same process but with hash map implementation

    auto hashBeginning = chrono::steady_clock::now();
    
    for (const auto& file : records) {// faster than the Btree's insertion
      groups_of_hashes[file.size_of_file].push_back(file.path_of_file);
    }
    auto hashEnding = chrono::steady_clock::now();

    double HashMS = chrono::duration<double, milli> (hashEnding - hashBeginning).count();

    Gabriel_hash_totalMS += HashMS;

    bool valid = bt.validator();//calls validator
    bool matchingGroups = true;  //inital grouping comparison

    if (groups_of_hashes.empty() && !records.empty()) {// in the case of an empty hash map
      matchingGroups = false;
    }

    for (const auto& [size, paths] : groups_of_hashes) { //comparision between groups
      vector<string> btreePaths = bt.search(size); //searching the btree
      vector<string> expectedPaths = paths;// copy hash map's paths
//both vectorsget sorted
      sort(btreePaths.begin(), btreePaths.end());
      sort(expectedPaths.begin(), expectedPaths.end());
//both are compared
      if (btreePaths != expectedPaths) {
        matchingGroups = false;
        break;
      }
    }
	  ///visual of trial results
    cout << endl << "Trial " << run << endl;
    cout << "B-tree insertion: " << BtreeMS << "ms" << endl;
    cout << "Hashmap insertion: " << HashMS << "ms" << endl;    
    cout << "Btree valid: " << valid << endl;
    cout << "Groups match: " << matchingGroups <<endl;

    if (!valid || !matchingGroups) {// stops everthing in the case correctness fail
      cerr << "Benchmark correctness check failed." <<endl;
      return 1;
    }
  }
  cout << endl<< "-----AVERAGE RESULTS------" << endl;
  cout << "Files processed: " << records.size() << endl;
  cout << "Average Btree insertion: " << Isabelle_Btree_totalMS/trials << "ms" << endl;
  cout << "Average hashmap insertion: " << Gabriel_hash_totalMS/trials << "ms" << endl;

  cout << "Unique file sizes: ";

  unordered_map<uintmax_t, bool> uniqueSizes;

  for (const auto& files : records) {
    uniqueSizes[files.size_of_file] = true;
  }
  cout << uniqueSizes.size() << endl;

  cout << "All correctness checks passed." << endl;

  return 0 ;

    
}
