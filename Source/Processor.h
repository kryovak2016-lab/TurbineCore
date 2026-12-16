#include <atomic>   // at top of file with the other includes

// inside the class, public:
std::atomic<float> outputLevel { 0.0f };
outputLevel.store (buffer.getMagnitude (0, buffer.getNumSamples()));
