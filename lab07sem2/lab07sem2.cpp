#include <iostream>
#include <thread>
#include <chrono>
#include <mutex>
#include <condition_variable>
#include <string>
#include <cstdlib>
#include <ctime>
#include <future>

void insertion_sort(double* arr, int left, int right) {
    for (int i = left + 1; i <= right; ++i) {
        double key = arr[i];
        int j = i - 1;
        while (j >= left && arr[j] > key) {
            arr[j + 1] = arr[j];
            --j;
        }
        arr[j + 1] = key;
    }
}

double* copy_array(const double* source, int size) {
    double* dest = new double[size];
    for (int i = 0; i < size; ++i) {
        dest[i] = source[i];
    }
    return dest;
}

void print_array(const double* arr, int size, const std::string& message) {
    std::cout << message;
    for (int i = 0; i < size; ++i) {
        std::cout << arr[i] << " ";
    }
    std::cout << std::endl;
}

void sort_and_print_async(double* arr, int left, int right,
    const std::string& thread_name, int delay_ms) {
    insertion_sort(arr, left, right);
    for (int i = left; i <= right; ++i) {
        std::cout << "\n" << thread_name << ": ";
        if (delay_ms > 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
        std::cout << arr[i];
    }
    std::cout << std::endl;
}

std::mutex print_mutex;
std::mutex cv_mutex;
std::condition_variable cv;
int finished_threads = 0;

void sort_and_print_lg(double* arr, int left, int right,
    const std::string& thread_name, int delay_ms) {
    insertion_sort(arr, left, right);
    for (int i = left; i <= right; ++i) {
        {
            std::lock_guard<std::mutex> lock(print_mutex);
            std::cout << thread_name << " " << arr[i] << std::endl;
        }
        if (delay_ms > 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }
    {
        std::lock_guard<std::mutex> lock(cv_mutex);
        ++finished_threads;
        std::cout << "[Main thread] Alert from " << thread_name
            << ". Finished threads: " << finished_threads << std::endl;
    }
    cv.notify_one();
}

void sort_and_print_ul(double* arr, int left, int right,
    const std::string& thread_name, int delay_ms) {
    insertion_sort(arr, left, right);
    for (int i = left; i <= right; ++i) {
        {
            std::unique_lock<std::mutex> lock(print_mutex);
            std::cout << thread_name << " " << arr[i] << std::endl;
            lock.unlock();
        }
        if (delay_ms > 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }
    {
        std::lock_guard<std::mutex> lock(cv_mutex);
        ++finished_threads;
        std::cout << "[Main thread] Alert from " << thread_name
            << ". Finished threads: " << finished_threads << std::endl;
    }
    cv.notify_one();
}

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    const int N = 20;
    const int DELAY_MS = 10;

    double* original = new double[N];
    for (int i = 0; i < N; ++i) {
        original[i] = (std::rand() % 1000) / 1000.0;
    }

    std::cout << "Original array:" << std::endl;
    print_array(original, N, "");
    std::cout << std::endl;

    std::cout << "PART 1: Using std::async (future)" << std::endl;
    double* arr_async = copy_array(original, N);

    std::future<void> f1 = std::async(std::launch::async, sort_and_print_async,
        arr_async, 0, N / 2 - 1, "thread1", 0);
    std::future<void> f2 = std::async(std::launch::async, sort_and_print_async,
        arr_async, N / 2, N - 1, "thread2", 0);
    f1.get();
    f2.get();

    std::future<void> f3 = std::async(std::launch::async, sort_and_print_async,
        arr_async, 0, N - 1, "thread3", 0);
    f3.get();

    std::cout << "Result after async sorting (full array):" << std::endl;
    print_array(arr_async, N, "");
    delete[] arr_async;

    std::cout << "\nPART 2: Using std::thread with synchronization" << std::endl;

    std::cout << "Synchronization with lock_guard" << std::endl;
    double* arr_lg = copy_array(original, N);
    finished_threads = 0;

    std::thread t1_lg(sort_and_print_lg, arr_lg, 0, N / 2 - 1, "thread1", DELAY_MS);
    std::thread t2_lg(sort_and_print_lg, arr_lg, N / 2, N - 1, "thread2", DELAY_MS);
    t1_lg.join();
    t2_lg.join();

    std::thread t3_lg(sort_and_print_lg, arr_lg, 0, N - 1, "thread3", DELAY_MS);
    t3_lg.join();

    {
        std::unique_lock<std::mutex> lock(cv_mutex);
        cv.wait(lock, [] { return finished_threads == 3; });
    }
    std::cout << "Result after synchronized sort (lock_guard):" << std::endl;
    print_array(arr_lg, N, "");
    delete[] arr_lg;

    std::cout << "\nSynchronization with unique_lock" << std::endl;
    double* arr_ul = copy_array(original, N);
    finished_threads = 0;

    std::thread t1_ul(sort_and_print_ul, arr_ul, 0, N / 2 - 1, "thread1", DELAY_MS);
    std::thread t2_ul(sort_and_print_ul, arr_ul, N / 2, N - 1, "thread2", DELAY_MS);
    t1_ul.join();
    t2_ul.join();

    std::thread t3_ul(sort_and_print_ul, arr_ul, 0, N - 1, "thread3", DELAY_MS);
    t3_ul.join();

    {
        std::unique_lock<std::mutex> lock(cv_mutex);
        cv.wait(lock, [] { return finished_threads == 3; });
    }
    std::cout << "Result after synchronized sort (unique_lock):" << std::endl;
    print_array(arr_ul, N, "");
    delete[] arr_ul;

    delete[] original;
    std::cout << "\nAll threads hav finished. Program completed." << std::endl;

    return 0;
}