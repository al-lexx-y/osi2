#include <iostream>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>
#include <cstring>
#include <fcntl.h>

using namespace std;

void *shared_addr = nullptr;
int file_handle = -1;
bool mapping_active = false;
size_t region_size = 0;
char target_file[256] = {0};

void perform_mapping() {
    if(mapping_active) {
        cout << "Mapping already performed" << endl;
        return;
    }
    if(file_handle != -1) {
        close(file_handle);
        file_handle = -1;
    }

    cout << "Enter file name (in English with extension): ";
    cin >> target_file;
    if(access(target_file, F_OK) != 0) {
        cout << "File '" << target_file << "' not found!" << endl;
        return;
    }
   
    file_handle = open(target_file, O_RDWR, S_IRUSR | S_IWUSR);
    if(file_handle == -1) {
        cout << "Error opening file" << endl;
        return;
    }
    
    struct stat st;
    if(fstat(file_handle, &st) == -1) {
        cout << "Error getting file information" << endl;
        close(file_handle);
        file_handle = -1;
        return;
    }

    region_size = st.st_size;

    if(region_size == 0) {
        cout << "File is empty" << endl;
        close(file_handle);
        file_handle = -1;
        return;
    }
    
    long page_sz = sysconf(_SC_PAGESIZE);
    if(region_size % page_sz != 0) {
        cout << "File size is not page-aligned" << endl;
    }

    shared_addr = mmap(NULL, region_size, PROT_READ, MAP_SHARED, file_handle, 0);
    if(shared_addr == MAP_FAILED) {
        cout << "Error mapping to memory" << endl;
        close(file_handle);
        file_handle = -1;
        return;
    } else {
        cout << "Mapping completed successfully" << endl;
        cout << "Size: " << region_size << " bytes" << endl;
        mapping_active = true;
    }        
}

void read_from_memory() {
    if(!mapping_active || shared_addr == NULL || shared_addr == MAP_FAILED) {
        cout << "Please perform mapping first (option 1)" << endl;
        return;
    }
    
    int wait_counter = 0;
    while(access("ready.flag", F_OK) != 0) {
        usleep(100000);
        wait_counter++;
        if(wait_counter > 3000) {
            cout << "Timeout: data not ready" << endl;
            return;
        }
    }
    
    const char* data_ptr = (const char*)shared_addr;
    size_t len = strnlen(data_ptr, region_size);
    
    if(len < region_size) {
        cout << "Read: " << data_ptr << endl;
    } else {
        cout << "Data (first " << region_size << " bytes): ";
        cout.write(data_ptr, region_size);
        cout << endl;
    }
    
    FILE *flag = fopen("done.flag", "w");
    if(flag) {
        fclose(flag);
        cout << "Read confirmation sent" << endl;
    }
}

void finish_work() {
    if(mapping_active) {
        if(munmap(shared_addr, region_size) == -1) {
            cout << "Error unmapping memory" << endl;
        } else {
            cout << "Mapping removed" << endl;
        }
        if(file_handle != -1) {
            close(file_handle);
            file_handle = -1;
        }
        mapping_active = false;
        shared_addr = NULL;
        region_size = 0;
    }
    cout << "Client shutting down" << endl;
    cout << "Press Enter to exit" << endl;        
    cin.ignore();
    cin.get();
    exit(0);
}

int main() {
    cout << "Laboratory Work #2, Task 2.2 - Client" << endl;
    
    while(true) {
        cout << "\n--- Client Menu ---" << endl;
        cout << "1. Perform mapping" << endl;
        cout << "2. Read data" << endl;
        cout << "3. Shutdown" << endl;
        cout << "Select option: ";
        
        int choice;
        cin >> choice;
        
        switch(choice) {
            case 1:
                perform_mapping();
                break;
            case 2:
                read_from_memory();
                break;
            case 3:
                finish_work();
                break;
            default:
                cout << "Invalid choice" << endl;
        }
    }
}
