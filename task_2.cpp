// task 2 - multi-threaded single file copying 

// required libraries 
#include <pthread.h> // threads library
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>

// create a structure to store the source and destination file paths and the file index
#include <iostream>
#include <fstream>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <vector>

std::queue<std::string> sharedQueue;
std::mutex mtx;
std::condition_variable cv;
bool finished = false;

void reader(int id, std::ifstream &infile) {
    std::string line;
    while (true) {
        std::unique_lock<std::mutex> lock(mtx);
        if (sharedQueue.size() >= 20) {
            cv.wait(lock); // Wait if the queue is full
        }
        if (getline(infile, line)) {
            sharedQueue.push(line);
            std::cout << "Reader " << id << " read a line.\n";
        } else {
            break;
        }
        cv.notify_all();
    }
    finished = true;
    cv.notify_all();
}

void writer(int id, std::ofstream &outfile) {
    while (true) {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [] { return !sharedQueue.empty() || finished; }); // Wait if the queue is empty
        
        if (!sharedQueue.empty()) {
            std::string line = sharedQueue.front();
            sharedQueue.pop();
            outfile << line << "\n";
            std::cout << "Writer " << id << " wrote a line.\n";
            cv.notify_all();
        } else if (finished) {
            break;
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <num_threads> <source_file> <destination_file>\n";
        return 1;
    }

    int num_threads = std::stoi(argv[1]);
    std::ifstream infile(argv[2]);
    std::ofstream outfile(argv[3]);

    if (!infile.is_open() || !outfile.is_open()) {
        std::cerr << "Failed to open files.\n";
        return 1;
    }

    std::vector<std::thread> readers, writers;

    for (int i = 0; i < num_threads; ++i) {
        readers.emplace_back(reader, i + 1, std::ref(infile));
        writers.emplace_back(writer, i + 1, std::ref(outfile));
    }

    for (auto &t : readers) {
        t.join();
    }
    finished = true;
    cv.notify_all();
    for (auto &t : writers) {
        t.join();
    }

    infile.close();
    outfile.close();

    return 0;
}
