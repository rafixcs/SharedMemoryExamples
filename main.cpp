#include <iostream>
#include <thread>
#include <boost/interprocess/shared_memory_object.hpp>
#include <boost/interprocess/mapped_region.hpp>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <future>
#include <queue>

void printMessage(const std::string& message) {
    std::cout << message << std::endl;
}

void testPrintThread() {
    std::vector<std::thread> threads;

    for (int i=0; i < 10; i++) {

    }

    std::thread t1(printMessage, "Hello from thread 1");
    std::thread t2(printMessage, "Hello from thread 2");

    t1.join();
    t2.join();
}

//------------------------------------------------------------------------------------------

int counter = 0;
std::mutex m;

void incrementCounter(int iterations) {
    for (int i = 0; i < iterations; i++) {
        std::lock_guard<std::mutex> lock(m);
        counter++;
    }
}

void testCounterThreading() {
    std::thread t1(incrementCounter, 1000);
    std::thread t2(incrementCounter, 1000);

    t1.join();
    t2.join();

    std::cout << "Final counter: " << counter << std::endl;
}

//------------------------------------------------------------------------------------------

std::queue<int> dataQueue;
std::mutex mtx;
std::condition_variable cv;
bool finished = false;

void producer() {
    for (int i=0; i < 10; i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        std::lock_guard<std::mutex> lock(mtx);
        dataQueue.push(i);
        std::cout << "Produced: " << i << "\n";
        cv.notify_one();
    }

    finished = true;
    cv.notify_all();
}

void consumer() {
    while (true) {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, []{ return !dataQueue.empty() || finished; });

        while (!dataQueue.empty()) {
            int value = dataQueue.front();
            dataQueue.pop();
            std::cout << "Consumed: " << value << "\n";
        }

        if (finished && dataQueue.empty()) break;
    }
}

void testProducerConsumerThreading() {
    std::thread prod(producer);
    std::thread cons(consumer);

    prod.join();
    cons.join();
}

//------------------------------------------------------------------------------------------

void worker(int id, int workload) {
    std::cout << "Thread " << id << " processing " << workload << " items\n";
    std::this_thread::sleep_for(std::chrono::milliseconds(workload * 100));
    std::cout << "Thread " << id << " finished\n";
}

void testPoolThreading() {
    std::vector<std::thread> threads;
    for (int i=10; i > 0; i--) {
        threads.emplace_back(worker, 10-i, i-1);
    }

    for (auto& t : threads) {
        t.join();
    }
}

//------------------------------------------------------------------------------------------

int calculate(int x) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    return x * x;
}

void testAsyncAndFutureThreading() {
    std::future<int> result = std::async(std::launch::async, calculate, 5);
    std::cout << "Doing other work...\n";
    std::cout << "Result: " << result.get() << "\n";
}

//------------------------------------------------------------------------------------------

namespace bip = boost::interprocess;

void writer() {
    bip::shared_memory_object::remove("MySharedMemory");

    bip::shared_memory_object shm(
        bip::create_only,
        "MySharedMemory",
        bip::read_write
    );

    shm.truncate(1024);

    bip::mapped_region region(shm, bip::read_write);

    std::strcpy(static_cast<char*>(region.get_address()), "Hello from writer!");
    std::cout << "Data written to shared memory" << std::endl;
}

void reader() {
    bip::shared_memory_object shm(
        bip::open_only,
        "MySharedMemory",
        bip::read_only
    );

    bip::mapped_region region(shm, bip::read_only);

    char * buffer = static_cast<char*>(region.get_address());
    std::cout << "Data read: " << buffer << std::endl;

    bip::shared_memory_object::remove("MySharedMemory");

}

void read_with_wait() {
    bool found = false;
    int attempts = 0;
    const int max_attempts = 10;

    while (!found && attempts < max_attempts) {
        try {
            reader();
            found = true;
        }catch (bip::interprocess_exception& e) {
            attempts++;
            std::cout << "Attempt: " << attempts << "\n";
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
        }
    }

    if (!found) {
        std::cout << "No data found!\n";
    }

}

void write_with_delay() {
    std::this_thread::sleep_for(std::chrono::seconds(1));

    writer();
}

int main()
{
    bip::shared_memory_object::remove("MySharedMemory");

    std::thread writer_proc(write_with_delay);
    std::thread reader_proc(read_with_wait);

    writer_proc.join();
    reader_proc.join();

    return 0;
}