#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <iomanip>
using namespace std;

class IMemory {
public:
    virtual ~IMemory() = default;
    virtual void store(int address, int value) = 0;
    virtual int load(int address) const = 0;
    virtual void loadProgram(const vector<string>& program) = 0;
    virtual void displayMemory() const = 0;
    virtual int getSize() const = 0;
};

class ICPUComponent {
public:
    virtual ~ICPUComponent()=default;
};

class IInstructionHandler {
public:
    virtual ~IInstructionHandler() = default;
    virtual pair<string, int> fetch(int address) = 0;
    virtual void decode(const string& instrution, int operand) = 0;
    virtual bool execute() = 0;
};

class RAM : public IMemory {
private:
    vector<int> memory;
    map<int, string>  instructions;
    static const int MEMORY_SIZE = 100;

public:
    RAM() : memory(MEMORY_SIZE) {};

    void store(int address, int value) override {
        if (address >= 0 && address < MEMORY_SIZE){
            memory[address] = value;
        }
    }

    int load(int address) const override {
        if (address >= 0 && address < MEMORY_SIZE){
            return memory[address];   // fixed: should return memory[address], not MEMORY_SIZE
        }
        return 0;
    }

    void loadProgram(const vector<string>& program) override {
        for (unsigned int i = 0;i< program.size(); i++) {
            istringstream iss(program[i]);
            string addr, instr, operand;
            iss >> addr >> instr >> operand;

            int address = stoi(addr);
            instructions[address] = instr;

            if(instr == "DAT") {
                memory[address] = stoi(operand);
            }else if(operand != "") {
                memory[address] = stoi(operand);
            }
        }
    }

    string getInstruction(int address) const {
        auto it = instructions.find(address);
        return (it != instructions.end()) ? it->second : "";
    }

    void displayMemory() const {
        for (int i = 0; i < 20; i++) {
            cout << "Address " << setw(2) << i << ": "
                << setw(6) << memory[i];
            auto it = instructions.find(i);
            if (it != instructions.end()) {
                cout << " (" << it ->second << ")";
            }
            cout << endl;
        }
    }

    int getSize() const override {return MEMORY_SIZE;}
};

class FetchUnit : public ICPUComponent {
private:
    const RAM* ram;
    int programCounter;

public:
    FetchUnit(const RAM* memory) : ram(memory), programCounter(0) {}

    pair<string, int> fetchInstruction() {
        string instruction = ram->getInstruction(programCounter);
        int operand = ram->load(programCounter);
        return make_pair(instruction, operand);
    }

    void incrementPC() { programCounter++;}
    void setPC(int address) { programCounter = address ;}
    int getPC() const {return programCounter;}
};

class DecodeUnit : public ICPUComponent {
private:
    string currentInstruction;
    int currentOperand;

public:
    void decode(const string& instrution, int operand) {
        currentInstruction = instrution;
        currentOperand = operand;
        cout << "Decoded: " <<instrution << " "<<operand<<endl;
    }

    string getInstruction() const { return currentInstruction; }
    int getOperand() const { return currentOperand; }
};

class ExecuteUnit : public ICPUComponent {
private:
    RAM* ram;
    FetchUnit* fetchUnit;
    int accumulator;
    bool haltFlag;
public:
    ExecuteUnit(RAM* memory, FetchUnit* fetch) 
        : ram(memory), fetchUnit(fetch), accumulator(0), haltFlag(false) {}
    
    bool execute(const string& instruction, int operand) {
        if (instruction == "LDA") {
           accumulator = ram->load(operand); 
        }else if(instruction == "STA"){
            ram->store(operand, accumulator);
        }else if (instruction == "SUB") {
           accumulator -= ram->load(operand); 
        }else if (instruction == "BRZ") {
            if (accumulator == 0){
                fetchUnit->setPC(operand);
                return true;
            }
        }else if (instruction == "BRA"){
            fetchUnit->setPC(operand);
            return true;
        }else if (instruction == "HLT") {
            haltFlag = true;
            cout << "HALT" <<endl;
            return false;
        }
        return true;
    }

    int getAccumulator() const {return accumulator; }
    bool isHalted() const { return haltFlag ;}
};

class CPU : public IInstructionHandler {
private:
    RAM* ram ;
    FetchUnit* fetchUnit;
    DecodeUnit* decodeUnit;
    ExecuteUnit* executeUnit;
    int cycleCount;

public:
    CPU(RAM* memory) : ram(memory), cycleCount(0) {
        fetchUnit = new FetchUnit(memory);
        decodeUnit = new DecodeUnit();
        executeUnit = new ExecuteUnit(memory, fetchUnit);
    }

    ~CPU() {
        delete fetchUnit;
        delete decodeUnit;
        delete executeUnit;
    }

    pair<string,int> fetch(int address) override {
        return fetchUnit->fetchInstruction();
    }

    void decode(const string& instruction, int operand) override {
        decodeUnit->decode(instruction, operand);
    }

    bool execute() override {
        std::pair<std::string,int> instr = fetchUnit->fetchInstruction();
        std::string instruction = instr.first;
        int operand = instr.second;
        
        if (instruction.empty()) {
            std::cout << "No instruction at PC=" << fetchUnit->getPC() << std::endl;
            return false;
        }

        decode(instruction, operand);
        
        bool shouldContinue = executeUnit->execute(instruction, operand);
        
        if (executeUnit->isHalted()) {
            return false;
        }

        if (instruction != "BRA" && !(instruction == "BRZ" && executeUnit->getAccumulator() == 0)) {
            fetchUnit->incrementPC();
        }

        cycleCount++;
        return shouldContinue;
    }

    void run(){
        cout << "CPU EXECUTION" << endl;
        cycleCount = 0;

        while (execute() && cycleCount < 100) { 
            std::cout << "PC=" << fetchUnit->getPC() 
            << ", ACC=" << executeUnit->getAccumulator() 
            << ", Cycle=" << cycleCount << std::endl;
            std::cout << "------------------------" << std::endl;
        }
        
        std::cout << "\n=== Execution Complete ===" << std::endl;
        std::cout << "Total cycles: " << cycleCount << std::endl;
        std::cout << "Final accumulator value: " << executeUnit->getAccumulator() << std::endl;
    }

    void displayStatus() const {
        std::cout << "\n=== CPU Status ===" << std::endl;
        std::cout << "Program Counter: " << fetchUnit->getPC() << std::endl;
        std::cout << "Accumulator: " << executeUnit->getAccumulator() << std::endl;
        std::cout << "Cycles executed: " << cycleCount << std::endl;
        std::cout << "Halted: " << (executeUnit->isHalted() ? "Yes" : "No") << std::endl;
    }
};

class ComputerSystem {
private:
    RAM* ram;
    CPU* cpu;

public:
    ComputerSystem(){
        ram = new RAM();
        cpu = new CPU(ram);
    }

    ~ComputerSystem(){
        delete cpu;
        delete ram;
    }

    void loadProgram(const vector<string>& program) {
        ram->loadProgram(program);
    }

    void run() {
        cpu->run();
    }

    void displayMemory() const {
        ram->displayMemory();
    }

    void dispalyCPUStatus() const {
        cpu->displayStatus();
    }
};

void testCase(ComputerSystem& system) {
    std::cout << "\n" << std::string(50, '=') << std::endl;
    std::cout << "TEST CASE 1: Basic Loop with Subtraction" << std::endl;
    std::cout << std::string(50, '=') << std::endl;
    
    std::vector<std::string> program = {
        "00 LDA 80",
        "01 SUB 10", 
        "02 STA 80",
        "03 BRZ 05",
        "04 BRA 00",
        "05 HLT",
        "10 DAT 10",
        "80 DAT 50"
    };
    
    system.loadProgram(program);
    system.displayMemory();
    system.run();
    system.displayMemory();
}

int main(){
    try {
        ComputerSystem system;
        testCase(system);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
