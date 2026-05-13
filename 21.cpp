#include <windows.h>
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <cstring>

using namespace std;

struct AllocatedBlock {
    uintptr_t address;
    size_t size;
    string comment;
};
vector<AllocatedBlock> MemoryBlocks;

string GetProtectionString(DWORD protect);
void SetConsoleTextColor(int text, int background = 0);
void DisplayMemoryTable();
void Task_GetSystemInfo();
void Task_GetMemoryStatus();
void Task_QueryMemoryRegion();
void Task_ReserveThenCommit();
void Task_ReserveAndCommitTogether();
void Task_WriteToMemory();
void Task_ChangeMemoryProtection();
void Task_FreeMemoryBlock();
void Task_ShowMemoryTable();
void Task_ReadWrittenData();

const int C_BLACK = 0;
const int C_BLUE = 1;
const int C_GREEN = 2;
const int C_RED = 4;
const int C_YELLOW = 14;
const int C_WHITE = 15;

void SetConsoleTextColor(int text, int background) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, (WORD)((background << 4) | text));
}

string GetProtectionString(DWORD protect) {
    string result;
    switch(protect & 0xFF) {
        case PAGE_NOACCESS:          result = "PAGE_NOACCESS"; break;
        case PAGE_READONLY:          result = "PAGE_READONLY"; break;
        case PAGE_READWRITE:         result = "PAGE_READWRITE"; break;
        case PAGE_WRITECOPY:         result = "PAGE_WRITECOPY"; break;
        case PAGE_EXECUTE:           result = "PAGE_EXECUTE"; break;
        case PAGE_EXECUTE_READ:      result = "PAGE_EXECUTE_READ"; break;
        case PAGE_EXECUTE_READWRITE: result = "PAGE_EXECUTE_READWRITE"; break;
        case PAGE_EXECUTE_WRITECOPY: result = "PAGE_EXECUTE_WRITECOPY"; break;
        case PAGE_GUARD:             result = "PAGE_GUARD"; break;
        case PAGE_NOCACHE:           result = "PAGE_NOCACHE"; break;
        case PAGE_WRITECOMBINE:      result = "PAGE_WRITECOMBINE"; break;
        default:                     result = "UNKNOWN";
    }
    if (protect & PAGE_GUARD) result += " | PAGE_GUARD";
    if (protect & PAGE_NOCACHE) result += " | PAGE_NOCACHE";
    if (protect & PAGE_WRITECOMBINE) result += " | PAGE_WRITECOMBINE";
    return result;
}

void DisplayMemoryTable() {
    if (MemoryBlocks.empty()) {
        cout << "No memory blocks allocated" << endl;
        return;
    }
    int addrWidth = (sizeof(uintptr_t) == 8) ? 16 : 8;
    cout << "\n" << string(70, '-') << endl;
    cout << "  #    ADDRESS" << string(max(0, addrWidth - 4), ' ') << "        SIZE        DESCRIPTION" << endl;
    cout << string(70, '-') << endl;
    for (size_t i = 0; i < MemoryBlocks.size(); i++) {
        cout << " " << setw(3) << i << "   ";
        cout << "0x" << hex << setw(addrWidth) << setfill('0') << MemoryBlocks[i].address << dec << setfill(' ') << "   ";
        cout << setw(8) << MemoryBlocks[i].size << " bytes   ";
        cout << MemoryBlocks[i].comment << endl;
    }
    cout << string(70, '-') << endl;
}

void Task_GetSystemInfo() {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    
    SetConsoleTextColor(C_BLUE); cout << "\n=== SYSTEM INFORMATION ===" << endl; SetConsoleTextColor(C_GREEN);
    cout << "Page size: " << sysInfo.dwPageSize << " bytes" << endl;
    cout << "Allocation granularity: " << sysInfo.dwAllocationGranularity << " bytes" << endl;
    cout << "Number of processors: " << sysInfo.dwNumberOfProcessors << endl;
    cout << "Minimum application address: " << sysInfo.lpMinimumApplicationAddress << endl;
    cout << "Maximum application address: " << sysInfo.lpMaximumApplicationAddress << endl;
    cout << "Processor architecture: ";
    switch(sysInfo.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64: cout << "x64"; break;
        case PROCESSOR_ARCHITECTURE_INTEL: cout << "x86 (32-bit)"; break;
        case PROCESSOR_ARCHITECTURE_ARM: cout << "ARM"; break;
        #ifdef PROCESSOR_ARCHITECTURE_ARM64
        case PROCESSOR_ARCHITECTURE_ARM64: cout << "ARM64"; break;
        #endif
        case PROCESSOR_ARCHITECTURE_IA64: cout << "Intel Itanium"; break;
        default: cout << "Unknown (code: " << sysInfo.wProcessorArchitecture << ")";
    }
    cout << endl;
}

void Task_GetMemoryStatus() {
    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(MEMORYSTATUSEX);
    if (GlobalMemoryStatusEx(&memStatus)) {
        SetConsoleTextColor(C_BLUE); cout << "\n=== VIRTUAL MEMORY STATUS ===" << endl; SetConsoleTextColor(C_GREEN);
        cout << "Physical memory load: " << memStatus.dwMemoryLoad << "%" << endl;
        cout << "Available physical memory: " << memStatus.ullAvailPhys / (1024 * 1024) << " MB" << endl;
        cout << "Total physical memory: " << memStatus.ullTotalPhys / (1024 * 1024) << " MB" << endl;
        cout << "Available virtual memory: " << memStatus.ullAvailVirtual / (1024 * 1024) << " MB" << endl;
        cout << "Total virtual memory: " << memStatus.ullTotalVirtual / (1024 * 1024) << " MB" << endl;
    } else {
        SetConsoleTextColor(C_RED); cout << "Error: " << GetLastError() << endl; SetConsoleTextColor(C_GREEN);
    }
}

void Task_QueryMemoryRegion() {
    unsigned long long address;
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    
    DisplayMemoryTable();
    cout << "Enter address (hex, from " << sysInfo.lpMinimumApplicationAddress << " to " << sysInfo.lpMaximumApplicationAddress << "): ";
    cin >> hex >> address;
    
    MEMORY_BASIC_INFORMATION memInfo;
    if (VirtualQuery((LPCVOID)address, &memInfo, sizeof(memInfo))) {
        SetConsoleTextColor(C_BLUE); cout << "\n=== MEMORY STATE AT ADDRESS 0x" << hex << address << dec << " ===" << endl; SetConsoleTextColor(C_GREEN);
        cout << "Region base address: " << memInfo.BaseAddress << endl;
        cout << "Region size: " << memInfo.RegionSize << " bytes" << endl;
        cout << "State: ";
        if (memInfo.State == MEM_COMMIT) cout << "COMMIT";
        else if (memInfo.State == MEM_RESERVE) cout << "RESERVE";
        else cout << "FREE";
        cout << endl;
        
        if (memInfo.State != MEM_FREE) {
            cout << "Type: ";
            if (memInfo.Type == MEM_PRIVATE) cout << "PRIVATE";
            else if (memInfo.Type == MEM_IMAGE) cout << "IMAGE";
            else cout << "MAPPED";
            cout << endl;
            cout << "Current protection: " << GetProtectionString(memInfo.Protect) << endl;
        }
    } else {
        SetConsoleTextColor(C_RED); cout << "VirtualQuery error: " << GetLastError() << endl; SetConsoleTextColor(C_GREEN);
    }
}

void Task_ReserveThenCommit() {
    int mode;
    cout << "Mode:\n1 - Automatic\n2 - Manual (enter address)\nChoice: ";
    cin >> mode;
    
    int blockCount;
    cout << "Number of 64KB blocks: ";
    cin >> blockCount;
    size_t totalSize = 64 * 1024 * blockCount;
    
    LPVOID baseAddr = NULL;
    
    if (mode == 2) {
        unsigned long long desiredAddr;
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        cout << "Enter desired address (hex, must be multiple of 65536): ";
        cin >> hex >> desiredAddr >> dec;
        baseAddr = VirtualAlloc((LPVOID)desiredAddr, totalSize, MEM_RESERVE, PAGE_NOACCESS);
        if (baseAddr != (LPVOID)desiredAddr) {
            SetConsoleTextColor(C_RED); cout << "Failed to reserve at specified address" << endl;
            if (baseAddr != NULL) {
                VirtualFree(baseAddr, 0, MEM_RELEASE);
            }
            SetConsoleTextColor(C_GREEN);
            return;
        }
    } else {
        baseAddr = VirtualAlloc(NULL, totalSize, MEM_RESERVE, PAGE_NOACCESS);
    }
    
    if (!baseAddr) {
        SetConsoleTextColor(C_RED); cout << "Reservation error: " << GetLastError() << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    cout << "Reserved " << totalSize << " bytes at address 0x" << hex << baseAddr << dec << endl;
    
    size_t committed = 0;
    while (committed < totalSize) {
        size_t toCommit;
        cout << "Enter commit size (0 to exit, " << (totalSize - committed) << " bytes left): ";
        cin >> toCommit;
        if (toCommit == 0) break;
        if (committed + toCommit > totalSize) {
            cout << "Size exceeds limit!" << endl;
            continue;
        }
        
        LPVOID commitAddr = VirtualAlloc((char*)baseAddr + committed, toCommit, MEM_COMMIT, PAGE_READWRITE);
        if (commitAddr) {
            committed += toCommit;
            cout << "Committed " << toCommit << " bytes at address 0x" << hex << commitAddr << dec << endl;
        } else {
            SetConsoleTextColor(C_RED); cout << "Commit error: " << GetLastError() << endl; SetConsoleTextColor(C_GREEN);
        }
    }
    
    MemoryBlocks.push_back({(uintptr_t)baseAddr, committed, "Separate allocation (reserve+commit)"});
}

void Task_ReserveAndCommitTogether() {
    int mode;
    cout << "Mode:\n1 - Automatic\n2 - Manual (enter address)\nChoice: ";
    cin >> mode;
    
    int blockCount;
    cout << "Number of 64KB blocks: ";
    cin >> blockCount;
    size_t totalSize = 64 * 1024 * blockCount;
    
    LPVOID baseAddr = NULL;
    DWORD flags = MEM_RESERVE | MEM_COMMIT;
    
    if (mode == 2) {
        unsigned long long desiredAddr;
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        cout << "Enter desired address (hex, must be multiple of 65536): ";
        cin >> hex >> desiredAddr >> dec;
        baseAddr = VirtualAlloc((LPVOID)desiredAddr, totalSize, flags, PAGE_READWRITE);
        if (baseAddr != (LPVOID)desiredAddr) {
            SetConsoleTextColor(C_RED); cout << "Failed to allocate at specified address" << endl;
            if (baseAddr != NULL) {
                VirtualFree(baseAddr, 0, MEM_RELEASE);
            }
            SetConsoleTextColor(C_GREEN);
            return;
        }
    } else {
        baseAddr = VirtualAlloc(NULL, totalSize, flags, PAGE_READWRITE);
    }
    
    if (baseAddr) {
        cout << "Allocated " << totalSize << " bytes at address 0x" << hex << baseAddr << dec << endl;
        MemoryBlocks.push_back({(uintptr_t)baseAddr, totalSize, "Simultaneous allocation"});
    } else {
        SetConsoleTextColor(C_RED); cout << "Allocation error: " << GetLastError() << endl; SetConsoleTextColor(C_GREEN);
    }
}

void Task_WriteToMemory() {
    if (MemoryBlocks.empty()) {
        SetConsoleTextColor(C_RED); cout << "No memory blocks allocated" << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    DisplayMemoryTable();
    int idx;
    cout << "Select block (number): ";
    cin >> idx;
    
    if (idx < 0 || idx >= (int)MemoryBlocks.size()) {
        SetConsoleTextColor(C_RED); cout << "Invalid number" << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    LPVOID addr = (LPVOID)MemoryBlocks[idx].address;
    size_t maxSize = MemoryBlocks[idx].size;
    
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery(addr, &mbi, sizeof(mbi))) {
        if ((mbi.Protect & PAGE_READWRITE) == 0 && 
            (mbi.Protect & PAGE_EXECUTE_READWRITE) == 0 &&
            (mbi.Protect & PAGE_WRITECOPY) == 0) {
            SetConsoleTextColor(C_RED);
            cout << "ERROR: Cannot write to this memory block!" << endl;
            cout << "Current protection: " << GetProtectionString(mbi.Protect) << endl;
            cout << "Use option 7 to change protection to READWRITE first." << endl;
            SetConsoleTextColor(C_GREEN);
            return;
        }
    }
    
    cin.ignore();
    string data;
    cout << "Enter string to write: ";
    getline(cin, data);
    
    if (data.length() + 1 > maxSize) {
        cout << "String truncated to " << maxSize << " bytes" << endl;
        data = data.substr(0, maxSize - 1);
    }
    
    strncpy((char*)addr, data.c_str(), maxSize - 1);
    ((char*)addr)[maxSize - 1] = '\0';
    
    cout << "Written: " << (char*)addr << endl;
    MemoryBlocks[idx].comment = "Contains data";
}

void Task_ChangeMemoryProtection() {
    if (MemoryBlocks.empty()) {
        SetConsoleTextColor(C_RED); cout << "No memory blocks allocated" << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    DisplayMemoryTable();
    int idx;
    cout << "Select block (number): ";
    cin >> idx;
    
    if (idx < 0 || idx >= (int)MemoryBlocks.size()) {
        SetConsoleTextColor(C_RED); cout << "Invalid number" << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    LPVOID addr = (LPVOID)MemoryBlocks[idx].address;
    MEMORY_BASIC_INFORMATION mbi;
    
    if (!VirtualQuery(addr, &mbi, sizeof(mbi))) {
        SetConsoleTextColor(C_RED); cout << "VirtualQuery error: " << GetLastError() << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    SetConsoleTextColor(C_YELLOW);
    cout << "\nCurrent protection: " << GetProtectionString(mbi.Protect) << endl;
    SetConsoleTextColor(C_GREEN);
    cout << "Select new protection:\n";
    cout << "1 - NOACCESS\n";
    cout << "2 - READONLY\n";
    cout << "3 - READWRITE\n";
    cout << "4 - EXECUTE\n";
    cout << "5 - EXECUTE_READ\n";
    cout << "6 - EXECUTE_READWRITE\n";
    SetConsoleTextColor(C_YELLOW);
    cout << "WARNING: READONLY or NOACCESS will prevent future writes!\n";
    SetConsoleTextColor(C_GREEN);
    cout << "Choice: ";
    
    int choice;
    cin >> choice;
    DWORD newProtect;
    switch(choice) {
        case 1: newProtect = PAGE_NOACCESS; break;
        case 2: newProtect = PAGE_READONLY; break;
        case 3: newProtect = PAGE_READWRITE; break;
        case 4: newProtect = PAGE_EXECUTE; break;
        case 5: newProtect = PAGE_EXECUTE_READ; break;
        case 6: newProtect = PAGE_EXECUTE_READWRITE; break;
        default: 
            SetConsoleTextColor(C_RED); cout << "Invalid choice!" << endl; SetConsoleTextColor(C_GREEN);
            return;
    }
    
    DWORD oldProtect;
    if (VirtualProtect(addr, mbi.RegionSize, newProtect, &oldProtect)) {
        SetConsoleTextColor(C_GREEN);
        cout << "\nProtection changed successfully!" << endl;
        cout << "Old protection: " << GetProtectionString(oldProtect) << endl;
        cout << "New protection: " << GetProtectionString(newProtect) << endl;
        
        if (newProtect == PAGE_READONLY || newProtect == PAGE_NOACCESS) {
            SetConsoleTextColor(C_YELLOW);
            cout << "\nNOTE: Memory is now protected!" << endl;
            cout << "Writing to this block will fail with an error message." << endl;
            cout << "Use option 7 again to restore READWRITE access if needed." << endl;
        }
        SetConsoleTextColor(C_GREEN);
    } else {
        SetConsoleTextColor(C_RED); 
        cout << "VirtualProtect error: " << GetLastError() << endl; 
        SetConsoleTextColor(C_GREEN);
    }
}

void Task_FreeMemoryBlock() {
    if (MemoryBlocks.empty()) {
        cout << "No blocks to free" << endl;
        return;
    }
    
    DisplayMemoryTable();
    int idx;
    cout << "Select block to free (number): ";
    cin >> idx;
    
    if (idx < 0 || idx >= (int)MemoryBlocks.size()) {
        SetConsoleTextColor(C_RED); cout << "Invalid number" << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    if (VirtualFree((LPVOID)MemoryBlocks[idx].address, 0, MEM_RELEASE)) {
        cout << "Block freed successfully" << endl;
        MemoryBlocks.erase(MemoryBlocks.begin() + idx);
    } else {
        SetConsoleTextColor(C_RED); cout << "Error freeing block: " << GetLastError() << endl; SetConsoleTextColor(C_GREEN);
    }
}

void Task_ShowMemoryTable() {
    DisplayMemoryTable();
}

void Task_ReadWrittenData() {
    if (MemoryBlocks.empty()) {
        SetConsoleTextColor(C_RED); cout << "No memory blocks allocated" << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    DisplayMemoryTable();
    int idx;
    cout << "Select block to read (number): ";
    cin >> idx;
    
    if (idx < 0 || idx >= (int)MemoryBlocks.size()) {
        SetConsoleTextColor(C_RED); cout << "Invalid number" << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    if (MemoryBlocks[idx].comment != "Contains data") {
        SetConsoleTextColor(C_YELLOW); cout << "No data written in this block" << endl; SetConsoleTextColor(C_GREEN);
        return;
    }
    
    LPVOID addr = (LPVOID)MemoryBlocks[idx].address;
    
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery(addr, &mbi, sizeof(mbi))) {
        if ((mbi.Protect & PAGE_READONLY) == 0 && 
            (mbi.Protect & PAGE_READWRITE) == 0 &&
            (mbi.Protect & PAGE_EXECUTE_READ) == 0 &&
            (mbi.Protect & PAGE_EXECUTE_READWRITE) == 0) {
            SetConsoleTextColor(C_RED);
            cout << "ERROR: Cannot read from this memory block!" << endl;
            cout << "Current protection: " << GetProtectionString(mbi.Protect) << endl;
            SetConsoleTextColor(C_GREEN);
            return;
        }
    }
    
    SetConsoleTextColor(C_GREEN);
    cout << "Data: " << (char*)addr << endl;
}

int main() {
    int choice;
    do {
        SetConsoleTextColor(C_GREEN);
        cout << "\nã============================================¬" << endl;
        cout << "¦   LABORATORY WORK No. 2, TASK 2.1        ¦" << endl;
        cout << "L============================================-" << endl;
        cout << "1  - System information (GetSystemInfo)" << endl;
        cout << "2  - Virtual memory status (GlobalMemoryStatusEx)" << endl;
        cout << "3  - Memory state by address (VirtualQuery)" << endl;
        cout << "4  - Separate reserve + commit (VirtualAlloc/VirtualFree)" << endl;
        cout << "5  - Simultaneous reserve + commit (VirtualAlloc)" << endl;
        cout << "6  - Write data to memory cells" << endl;
        cout << "7  - Change memory protection (VirtualProtect)" << endl;
        cout << "8  - Free memory block" << endl;
        cout << "9  - Show allocated addresses table" << endl;
        cout << "10 - Show written data" << endl;
        cout << "11 - Exit" << endl;
        cout << "----------------------------------------------" << endl;
        cout << "Your choice: ";
        
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input! Enter a number." << endl;
            continue;
        }
        
        switch(choice) {
            case 1: Task_GetSystemInfo(); break;
            case 2: Task_GetMemoryStatus(); break;
            case 3: Task_QueryMemoryRegion(); break;
            case 4: Task_ReserveThenCommit(); break;
            case 5: Task_ReserveAndCommitTogether(); break;
            case 6: Task_WriteToMemory(); break;
            case 7: Task_ChangeMemoryProtection(); break;
            case 8: Task_FreeMemoryBlock(); break;
            case 9: Task_ShowMemoryTable(); break;
            case 10: Task_ReadWrittenData(); break;
            case 11: cout << "Exiting program..." << endl; break;
            default: cout << "Invalid choice! Enter a number from 1 to 11." << endl;
        }
        
        if (choice != 11) {
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
        }
        
    } while (choice != 11);
    
    cout << "\nReleasing allocated memory..." << endl;
    
    if (!MemoryBlocks.empty()) {
        for (size_t i = 0; i < MemoryBlocks.size(); i++) {
            if (VirtualFree((LPVOID)MemoryBlocks[i].address, 0, MEM_RELEASE)) {
                cout << "Freed block " << i << ": 0x" << hex << MemoryBlocks[i].address << dec << endl;
            } else {
                cout << "Error freeing block " << i << ". Code: " << GetLastError() << endl;
            }
        }
        MemoryBlocks.clear();
        cout << "All memory freed." << endl;
    } else {
        cout << "No memory blocks allocated." << endl;
    }
    
    SetConsoleTextColor(C_WHITE);
    cout << "\nProgram finished." << endl;
    
    return 0;
}


