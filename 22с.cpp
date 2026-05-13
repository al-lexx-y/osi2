#include <iostream>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <cstring>
#include <limits>

using namespace std;

void *mapped_addr = nullptr;
int file_desc = -1;
bool is_mapped = false;
size_t mapping_size = 0;
char file_name[256] = {0};

void do_mapping() {
    if(is_mapped) {
        cout << "Mapping already active for file: " << file_name << endl;
        return;
    }
    
    cout << "Enter file name (in English with extension): ";
    cin >> file_name;
    
    if(strlen(file_name) == 0) {
        cout << "File name cannot be empty" << endl;
        return;
    }
    
    size_t user_size = 0;
    cout << "Enter memory size (in bytes): ";
    cin >> user_size;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    
    if(user_size == 0) {
        cout << "Using default size: 4096 bytes" << endl;
        user_size = 4096;
    }
    
    const size_t MAX_LIMIT = 100 * 1024 * 1024;
    if(user_size > MAX_LIMIT) {
        cout << "Size limited to " << MAX_LIMIT << " bytes" << endl;
        user_size = MAX_LIMIT;
    }
    
    long page_sz = sysconf(_SC_PAGESIZE);
    size_t aligned_sz = ((user_size + page_sz - 1) / page_sz) * page_sz;
    
    if(aligned_sz != user_size) {
        cout << "Aligned size: " << aligned_sz << " bytes" << endl;
    }
    
    if(access(file_name, F_OK) == 0) {
        char answer;
        cout << "File exists. Overwrite? (y/n): ";
        cin >> answer;
        if(answer != 'y' && answer != 'Y') {
            cout << "Cancelled." << endl;
            return;
        }
        unlink(file_name);
    }
    
    file_desc = open(file_name, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);
    if(file_desc == -1) {
        perror("open");
        return;
    }
    
    if(ftruncate(file_desc, aligned_sz) != 0) {
        perror("ftruncate");
        close(file_desc);
        file_desc = -1;
        return;
    }
    
    mapping_size = aligned_sz;
    mapped_addr = mmap(NULL, mapping_size, PROT_READ | PROT_WRITE, MAP_SHARED, file_desc, 0);
    if(mapped_addr == MAP_FAILED) {
        perror("mmap");
        close(file_desc);
        file_desc = -1;
        return;
    }
    
    memset(mapped_addr, 0, mapping_size);
    cout << "Mapping completed successfully" << endl;
    cout << "Size: " << mapping_size << " bytes" << endl;
    is_mapped = true;
}

void write_to_memory() {
    if(!is_mapped || mapped_addr == NULL || mapped_addr == MAP_FAILED) {
        cout << "Please perform mapping first (option 1)" << endl;
        return;
    }
    
    char* buffer = new char[mapping_size];
    
    cout << "Enter data (max " << (mapping_size - 1) << " bytes): ";
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.getline(buffer, mapping_size);
    
    size_t data_len = strlen(buffer);
    if(data_len == 0) {
        cout << "Empty string, write cancelled" << endl;
        delete[] buffer;
        return;
    }
    
    if(data_len >= mapping_size) {
        cout << "Data too large" << endl;
        delete[] buffer;
        return;
    }

    memset(mapped_addr, 0, mapping_size);
    strncpy((char*)mapped_addr, buffer, mapping_size - 1);
    ((char*)mapped_addr)[mapping_size - 1] = '\0';
    
    cout << "Written " << data_len << " bytes" << endl;
    
    msync(mapped_addr, mapping_size, MS_SYNC);
    
    delete[] buffer;

    FILE* flag = fopen("ready.flag", "w");
    if(flag) {
        fprintf(flag, "ready");
        fclose(flag);
        cout << "Waiting for client to read..." << endl;
    }
    
    int wait_count = 0;
    while(access("done.flag", F_OK) != 0) {
        usleep(100000);
        wait_count++;
        if(wait_count > 3000) {
            cout << "Timeout waiting for client" << endl;
            unlink("ready.flag");
            return;
        }
    }
    
    cout << "Client has read the data" << endl;
    cin.get();
    unlink("ready.flag");
    unlink("done.flag");
}

void shutdown() {
    if(is_mapped) {
        if(munmap(mapped_addr, mapping_size) == -1) {
            cout << "Error unmapping memory" << endl;
        } else {
            cout << "Mapping removed" << endl;
        }
        
        if(file_desc != -1) {
            close(file_desc);
            file_desc = -1;
        }
        
        is_mapped = false;
        mapped_addr = NULL;
        if(unlink(file_name) == 0) cout << "File " << file_name << " deleted" << endl;
    }
    
    cout << "Server shutting down" << endl;
    cout << "Press Enter to exit" << endl;
    cin.ignore();
    cin.get();
    exit(0);
}

int main() {
    cout << "Laboratory Work #2, Task 2.1 - Server" << endl;
    
    while(true) {
        cout << "\n--- Server Menu ---" << endl;
        cout << "1. Perform mapping" << endl;
        cout << "2. Write data" << endl;
        cout << "3. Shutdown" << endl;
        cout << "Select option: ";
        
        int choice;
        cin >> choice;
        
        switch(choice) {
            case 1:
                do_mapping();
                break;
            case 2:
                write_to_memory();
                break;
            case 3:
                shutdown();
                break;
            default:
                cout << "Invalid choice" << endl;
        }
    }
    return 0;
}
