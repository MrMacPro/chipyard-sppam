#include <stdio.h>
#include <stdint.h>

#define ARRAY_SIZE (1024 * 1024) // 4MB array
#define STRIDE 4 // Skip every 4 elements to create a distinct access map pattern (e.g. 10001000)

uint32_t data_array[ARRAY_SIZE];

void initialize_data() {
    for (int i = 0; i < ARRAY_SIZE; i++) {
        data_array[i] = i;
    }
}

// Function with a specific sparse access pattern that SPPAM is designed to learn
uint64_t run_pattern_workload() {
    uint64_t sum = 0;
    // Iterate over the array with a non-contiguous pattern
    for (int i = 0; i < ARRAY_SIZE; i += STRIDE) {
        sum += data_array[i];
    }
    return sum;
}

int main() {
    initialize_data();

    // Run the workload
    // A standard next-line prefetcher will fail to prefetch this accurately
    // because it will pull in data_array[i+1], data_array[i+2], etc.
    // SPPAM will map the 10001000 region state, encode the signature, 
    // and predict the stride-4 jumps directly!
    uint64_t result = run_pattern_workload();

    return 0;
}
