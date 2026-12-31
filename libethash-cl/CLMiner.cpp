/// OpenCL miner implementation.
///
/// @file
/// @copyright GNU General Public License

#include <boost/dll.hpp>

#include "CLMiner.h"
#include "CLDevice.h"
#include "CLMiner_kernel.h"
#include <libethcore/Farm.h>
#include <libcrypto/ethash.hpp>
#include <libcrypto/progpow.hpp>

#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace dev;
using namespace eth;

namespace dev
{
namespace eth
{
// WARNING: Do not change the value of the following constant
// unless you are prepared to make the neccessary adjustments
// to the assembly code for the binary kernels.
const size_t c_maxSearchResults = 15;

struct CLChannel : public LogChannel
{
    static const char* name() { return EthOrange "cl"; }
    static const int verbosity = 2;
    static const bool debug = false;
};
#define cllog clog(CLChannel)
#define ETHCL_LOG(_contents) cllog << _contents

/**
 * Returns the name of a numerical cl_int error
 * Takes constants from CL/cl.h and returns them in a readable format
 */
static const char* strClError(cl_int err)
{
    switch (err)
    {
    case CL_SUCCESS:
        return "CL_SUCCESS";
    case CL_DEVICE_NOT_FOUND:
        return "CL_DEVICE_NOT_FOUND";
    case CL_DEVICE_NOT_AVAILABLE:
        return "CL_DEVICE_NOT_AVAILABLE";
    case CL_COMPILER_NOT_AVAILABLE:
        return "CL_COMPILER_NOT_AVAILABLE";
    case CL_MEM_OBJECT_ALLOCATION_FAILURE:
        return "CL_MEM_OBJECT_ALLOCATION_FAILURE";
    case CL_OUT_OF_RESOURCES:
        return "CL_OUT_OF_RESOURCES";
    case CL_OUT_OF_HOST_MEMORY:
        return "CL_OUT_OF_HOST_MEMORY";
    case CL_PROFILING_INFO_NOT_AVAILABLE:
        return "CL_PROFILING_INFO_NOT_AVAILABLE";
    case CL_MEM_COPY_OVERLAP:
        return "CL_MEM_COPY_OVERLAP";
    case CL_IMAGE_FORMAT_MISMATCH:
        return "CL_IMAGE_FORMAT_MISMATCH";
    case CL_IMAGE_FORMAT_NOT_SUPPORTED:
        return "CL_IMAGE_FORMAT_NOT_SUPPORTED";
    case CL_BUILD_PROGRAM_FAILURE:
        return "CL_BUILD_PROGRAM_FAILURE";
    case CL_MAP_FAILURE:
        return "CL_MAP_FAILURE";
    case CL_MISALIGNED_SUB_BUFFER_OFFSET:
        return "CL_MISALIGNED_SUB_BUFFER_OFFSET";
    case CL_EXEC_STATUS_ERROR_FOR_EVENTS_IN_WAIT_LIST:
        return "CL_EXEC_STATUS_ERROR_FOR_EVENTS_IN_WAIT_LIST";

#ifdef CL_VERSION_1_2
    case CL_COMPILE_PROGRAM_FAILURE:
        return "CL_COMPILE_PROGRAM_FAILURE";
    case CL_LINKER_NOT_AVAILABLE:
        return "CL_LINKER_NOT_AVAILABLE";
    case CL_LINK_PROGRAM_FAILURE:
        return "CL_LINK_PROGRAM_FAILURE";
    case CL_DEVICE_PARTITION_FAILED:
        return "CL_DEVICE_PARTITION_FAILED";
    case CL_KERNEL_ARG_INFO_NOT_AVAILABLE:
        return "CL_KERNEL_ARG_INFO_NOT_AVAILABLE";
#endif  // CL_VERSION_1_2

    case CL_INVALID_VALUE:
        return "CL_INVALID_VALUE";
    case CL_INVALID_DEVICE_TYPE:
        return "CL_INVALID_DEVICE_TYPE";
    case CL_INVALID_PLATFORM:
        return "CL_INVALID_PLATFORM";
    case CL_INVALID_DEVICE:
        return "CL_INVALID_DEVICE";
    case CL_INVALID_CONTEXT:
        return "CL_INVALID_CONTEXT";
    case CL_INVALID_QUEUE_PROPERTIES:
        return "CL_INVALID_QUEUE_PROPERTIES";
    case CL_INVALID_COMMAND_QUEUE:
        return "CL_INVALID_COMMAND_QUEUE";
    case CL_INVALID_HOST_PTR:
        return "CL_INVALID_HOST_PTR";
    case CL_INVALID_MEM_OBJECT:
        return "CL_INVALID_MEM_OBJECT";
    case CL_INVALID_IMAGE_FORMAT_DESCRIPTOR:
        return "CL_INVALID_IMAGE_FORMAT_DESCRIPTOR";
    case CL_INVALID_IMAGE_SIZE:
        return "CL_INVALID_IMAGE_SIZE";
    case CL_INVALID_SAMPLER:
        return "CL_INVALID_SAMPLER";
    case CL_INVALID_BINARY:
        return "CL_INVALID_BINARY";
    case CL_INVALID_BUILD_OPTIONS:
        return "CL_INVALID_BUILD_OPTIONS";
    case CL_INVALID_PROGRAM:
        return "CL_INVALID_PROGRAM";
    case CL_INVALID_PROGRAM_EXECUTABLE:
        return "CL_INVALID_PROGRAM_EXECUTABLE";
    case CL_INVALID_KERNEL_NAME:
        return "CL_INVALID_KERNEL_NAME";
    case CL_INVALID_KERNEL_DEFINITION:
        return "CL_INVALID_KERNEL_DEFINITION";
    case CL_INVALID_KERNEL:
        return "CL_INVALID_KERNEL";
    case CL_INVALID_ARG_INDEX:
        return "CL_INVALID_ARG_INDEX";
    case CL_INVALID_ARG_VALUE:
        return "CL_INVALID_ARG_VALUE";
    case CL_INVALID_ARG_SIZE:
        return "CL_INVALID_ARG_SIZE";
    case CL_INVALID_KERNEL_ARGS:
        return "CL_INVALID_KERNEL_ARGS";
    case CL_INVALID_WORK_DIMENSION:
        return "CL_INVALID_WORK_DIMENSION";
    case CL_INVALID_WORK_GROUP_SIZE:
        return "CL_INVALID_WORK_GROUP_SIZE";
    case CL_INVALID_WORK_ITEM_SIZE:
        return "CL_INVALID_WORK_ITEM_SIZE";
    case CL_INVALID_GLOBAL_OFFSET:
        return "CL_INVALID_GLOBAL_OFFSET";
    case CL_INVALID_EVENT_WAIT_LIST:
        return "CL_INVALID_EVENT_WAIT_LIST";
    case CL_INVALID_EVENT:
        return "CL_INVALID_EVENT";
    case CL_INVALID_OPERATION:
        return "CL_INVALID_OPERATION";
    case CL_INVALID_GL_OBJECT:
        return "CL_INVALID_GL_OBJECT";
    case CL_INVALID_BUFFER_SIZE:
        return "CL_INVALID_BUFFER_SIZE";
    case CL_INVALID_MIP_LEVEL:
        return "CL_INVALID_MIP_LEVEL";
    case CL_INVALID_GLOBAL_WORK_SIZE:
        return "CL_INVALID_GLOBAL_WORK_SIZE";
    case CL_INVALID_PROPERTY:
        return "CL_INVALID_PROPERTY";

#ifdef CL_VERSION_1_2
    case CL_INVALID_IMAGE_DESCRIPTOR:
        return "CL_INVALID_IMAGE_DESCRIPTOR";
    case CL_INVALID_COMPILER_OPTIONS:
        return "CL_INVALID_COMPILER_OPTIONS";
    case CL_INVALID_LINKER_OPTIONS:
        return "CL_INVALID_LINKER_OPTIONS";
    case CL_INVALID_DEVICE_PARTITION_COUNT:
        return "CL_INVALID_DEVICE_PARTITION_COUNT";
#endif  // CL_VERSION_1_2

#ifdef CL_VERSION_2_0
    case CL_INVALID_PIPE_SIZE:
        return "CL_INVALID_PIPE_SIZE";
    case CL_INVALID_DEVICE_QUEUE:
        return "CL_INVALID_DEVICE_QUEUE";
#endif  // CL_VERSION_2_0

#ifdef CL_VERSION_2_2
    case CL_INVALID_SPEC_ID:
        return "CL_INVALID_SPEC_ID";
    case CL_MAX_SIZE_RESTRICTION_EXCEEDED:
        return "CL_MAX_SIZE_RESTRICTION_EXCEEDED";
#endif  // CL_VERSION_2_2
    }

    return "Unknown CL error encountered";
}

/**
 * Prints cl::Errors in a uniform way
 * @param msg text prepending the error message
 * @param clerr cl:Error object
 *
 * Prints errors in the format:
 *      msg: what(), string err() (numeric err())
 */
static std::string ethCLErrorHelper(const char* msg, cl::Error const& clerr)
{
    std::ostringstream osstream;
    osstream << msg << ": " << clerr.what() << ": " << strClError(clerr.err()) << " (" << clerr.err() << ")";
    return osstream.str();
}

namespace
{
unsigned checkedGlobalWorkSize(uint64_t size)
{
    if (size == 0 || size > std::numeric_limits<unsigned>::max())
        throw std::invalid_argument("--cl-global-work produces an invalid OpenCL global work size");
    return static_cast<unsigned>(size);
}

void addDefinition(std::string& _source, char const* _id, unsigned _value)
{
    char buf[256];
    sprintf(buf, "#define %s %uu\n", _id, _value);
    _source.insert(_source.begin(), buf, buf + strlen(buf));
}

std::vector<cl::Platform> getPlatforms()
{
    std::vector<cl::Platform> platforms;
    try
    {
        cl::Platform::get(&platforms);
    }
    catch (cl::Error const& err)
    {
#if defined(CL_PLATFORM_NOT_FOUND_KHR)
        if (err.err() == CL_PLATFORM_NOT_FOUND_KHR)
            std::cerr << "No OpenCL platforms found" << std::endl;
        else
#endif
            std::cerr << "OpenCL error : " << err.what();
    }
    return platforms;
}

std::vector<cl::Device> getDevices(std::vector<cl::Platform> const& _platforms, unsigned _platformId)
{
    std::vector<cl::Device> devices;
    size_t platform_num = std::min<size_t>(_platformId, _platforms.size() - 1);
    try
    {
        _platforms[platform_num].getDevices(CL_DEVICE_TYPE_GPU | CL_DEVICE_TYPE_ACCELERATOR, &devices);
    }
    catch (cl::Error const& err)
    {
        // if simply no devices found return empty vector
        if (err.err() != CL_DEVICE_NOT_FOUND)
            throw err;
    }
    return devices;
}

}  // namespace

}  // namespace eth
}  // namespace dev

CLMiner::CLMiner(unsigned _index, CLSettings _settings, DeviceDescriptor& _device)
  : Miner("cl-", _index), m_settings(_settings)
{
    m_deviceDescriptor = _device;
    m_settings.localWorkSize = ((m_settings.localWorkSize + 7) / 8) * 8;
    m_settings.globalWorkSize = checkedGlobalWorkSize(
        uint64_t{m_settings.localWorkSize} * m_settings.globalWorkSizeMultiplier);
    cllog << (m_settings.inlineMix ? "OpenCL inline mix kernel enabled" : "Legacy OpenCL mix kernel enabled");
}

CLMiner::~CLMiner()
{
    triggerStopWorking();
    kick_miner();
    stopWorking();
    cleanup();
}

void CLMiner::cleanup() noexcept
{
    m_searching = false;
    kick_miner();
    if (m_compileThread && m_compileThread->joinable())
        m_compileThread->join();
    m_compileThread.reset();

    try
    {
        if (m_queue())
            m_queue.finish();
    }
    catch (...)
    {}
    try
    {
        if (m_abortqueue())
            m_abortqueue.finish();
    }
    catch (...)
    {}

    m_searchKernel = cl::Kernel();
    m_nextSearchKernel = cl::Kernel();
    m_dagKernel = cl::Kernel();
    m_program = cl::Program();
    m_nextProgram = cl::Program();
    delete m_dag;
    m_dag = nullptr;
    delete m_light;
    m_light = nullptr;
    m_header = cl::Buffer();
    m_searchBuffer = cl::Buffer();
    m_queue = cl::CommandQueue();
    m_abortqueue = cl::CommandQueue();
    m_context = cl::Context();
    m_device = cl::Device();
    m_kernelReady = false;
    m_hasNextProgpowKernel = false;
}

// NOTE: The following struct must match the one defined in
// ethash.cl
struct SearchResults
{
    struct
    {
        uint32_t gid;
        // Can't use h256 data type here since h256 contains
        // more than raw data. Kernel returns raw mix hash.
        uint32_t mix[8];
        uint32_t pad[7];  // pad to 16 words for easy indexing
    } rslt[c_maxSearchResults];
    uint32_t count;
    uint32_t hashCount;
    uint32_t abort;
};

void CLMiner::workLoop()
{
    // Memory for zero-ing buffers. Cannot be static or const because crashes on macOS.
    static uint32_t zerox3[3] = {0, 0, 0};

    uint64_t startNonce = 0;
    uint64_t currentNonce = 0;
    uint64_t resumeNonce = 0;  // First nonce not yet launched for `current`
    uint64_t currentTarget = 0;
    bool nonceRangeExhausted = false;

    // The work package currently processed by GPU.
    WorkPackage current;
    current.header = h256();
    uint64_t old_period_seed = -1;
    int old_kernel_epoch = -1;
    int old_epoch = -1;

    try
    {
        if (!initDevice())
        {
            cleanup();
            return;
        }

        auto startCompile = [this](uint64_t period, std::shared_ptr<ethash::epoch_context> epochContext) {
            m_kernelReady = false;
            m_compileThread.reset(new std::thread([this, period, epochContext] {
                try
                {
                    asyncCompile(period, epochContext);
                }
                catch (const std::exception& ex)
                {
                    cllog << "Failed to compile ProgPoW kernel : " << ex.what();
                }
            }));
        };

        // Read results.
        SearchResults results;

        // zero the result count
        m_queue.enqueueWriteBuffer(m_searchBuffer, CL_TRUE, offsetof(SearchResults, count), sizeof(zerox3), zerox3);

        while (!shouldStop())
        {
            // Read results and counters together; the abort queue may update the final word.
            m_queue.enqueueReadBuffer(
                m_searchBuffer, CL_TRUE, 0, offsetof(SearchResults, abort), &results);
            results.count = std::min(results.count, static_cast<uint32_t>(c_maxSearchResults));
            // clean the solution count, hash count, and abort flag
            {
                std::scoped_lock lock(m_abortMutex);
                m_kickEnabled.store(false, std::memory_order_relaxed);
                m_queue.enqueueWriteBuffer(
                    m_searchBuffer, CL_TRUE, offsetof(SearchResults, count), sizeof(zerox3), zerox3);
            }
            m_searching = false;  // The blocking read and write waited for any launched kernel
            updateHashRate(m_settings.localWorkSize, results.hashCount);

            if (results.count)
            {
                for (uint32_t i = 0; i < results.count; i++)
                {
                    uint64_t nonce = currentNonce + results.rslt[i].gid;
                    h256 mix;
                    memcpy(mix.data(), (char*)results.rslt[i].mix, sizeof(results.rslt[i].mix));

                    Farm::f().submitProof(Solution{nonce, mix, current, std::chrono::steady_clock::now(), m_index});
                    cllog << EthWhite << "Job: " << current.header.abridged() << " Sol: 0x" << toHex(nonce)
                          << EthReset;
                }
            }

            const WorkPackage next = work();
            if (!next)
            {
                std::unique_lock l(x_work);
                m_new_work_signal.wait_for(l, std::chrono::milliseconds(50));
                continue;
            }
            if (!next.epochContext || !next.epoch || !next.block)
                continue;
            auto epochContext = next.epochContext;
            m_epochContext = epochContext;

            const bool workChanged = current.workGeneration != next.workGeneration;
            if (workChanged)
                nonceRangeExhausted = false;
            else if (nonceRangeExhausted)
            {
                std::unique_lock l(x_work);
                m_new_work_signal.wait_for(l, std::chrono::milliseconds(50));
                continue;
            }
            if (workChanged)
            {
                uint64_t period_seed = next.block.value() / progpow::kPeriodLength;
                uint32_t epoch = next.epoch.value();
                if (!m_hasNextProgpowKernel)
                {
                    m_nextProgpowPeriod = period_seed;
                    m_nextProgpowEpoch = epoch;
                    if (m_compileThread)
                    {
                        m_compileThread->join();
                    }
                    startCompile(period_seed, epochContext);
                    m_hasNextProgpowKernel = true;
                }

                if (old_period_seed != period_seed || old_kernel_epoch != static_cast<int>(epoch))
                {
                    if (m_compileThread)
                    {
                        m_compileThread->join();
                    }

                    // sanity check the next kernel
                    if (!m_kernelReady || period_seed != m_nextProgpowPeriod || epoch != m_nextProgpowEpoch)
                    {
                        // This shouldn't happen!!! Try to recover
                        m_nextProgpowPeriod = period_seed;
                        m_nextProgpowEpoch = epoch;
                        startCompile(period_seed, epochContext);
                        m_compileThread->join();
                    }
                    if (!m_kernelReady)
                    {
                        m_compileThread.reset();
                        m_hasNextProgpowKernel = false;
                        pause(MinerPauseEnum::PauseDueToInitEpochError, next);
                        continue;
                    }

                    m_program = m_nextProgram;
                    m_searchKernel = m_nextSearchKernel;
                    old_period_seed = period_seed;
                    old_kernel_epoch = epoch;
                    m_nextProgpowPeriod = period_seed + 1;
                    m_nextProgpowEpoch = epoch;
                    cllog << "Loaded period " << period_seed << " progpow kernel";
                    startCompile(period_seed + 1, epochContext);
                    continue;
                }
                if (next.epoch.has_value() && old_epoch != static_cast<int>(next.epoch.value()))
                {
                    if (!initEpoch(next))
                        continue;
                    old_epoch = static_cast<int>(next.epoch.value());
                    continue;
                }

                // Upper 64 bits of the boundary.
                const uint64_t target = (uint64_t)(u64)((u256)next.get_boundary() >> 192);

                currentTarget = target;

                startNonce = continuesNonceRange(current, next) ? resumeNonce : next.startNonce;

                // Update header constant buffer.
                m_queue.enqueueWriteBuffer(m_header, CL_TRUE, 0, 32, next.header.data());

                m_searchKernel.setArg(0, m_searchBuffer);  // Supply output buffer to kernel.
                m_searchKernel.setArg(1, m_header);        // Supply header buffer to kernel.
                m_searchKernel.setArg(2, *m_dag);          // Supply DAG buffer to kernel.
                m_searchKernel.setArg(4, target);

#ifdef DEV_BUILD
                if (g_logOptions & LOG_SWITCH)
                    cllog << "Switch time: "
                          << std::chrono::duration_cast<std::chrono::microseconds>(
                                 std::chrono::steady_clock::now() - m_workSwitchStart)
                                 .count()
                          << " us.";
#endif
            }

            const uint64_t remaining = remainingNonces(next, startNonce);
            // gpuBatchSize treats a zero range as unbounded, so a spent range launches nothing.
            const uint32_t launchWorkSize = next.nonceRange && !remaining ? 0 :
                gpuBatchSize(m_settings.globalWorkSize, m_settings.localWorkSize, currentTarget, remaining);
            if (!launchWorkSize)
            {
                cllog << "Nonce range exhausted (smaller than an OpenCL work group), waiting for new work";
                current = next;
                resumeNonce = startNonce;
                nonceRangeExhausted = true;
                continue;
            }

            // Run the kernel.
            m_searchKernel.setArg(3, startNonce);
            {
                std::scoped_lock lock(m_abortMutex);
                const WorkPackage latest = work();
                if (shouldStop())
                    break;
                if (!latest || latest.workGeneration != next.workGeneration)
                    continue;
                m_kickEnabled.store(true, std::memory_order_relaxed);
                m_queue.enqueueNDRangeKernel(
                    m_searchKernel, cl::NullRange, launchWorkSize, m_settings.localWorkSize);
                m_searching = true;  // For the hung-GPU watchdog, until the results are read
            }

            current = next;  // kernel now processing newest work
            currentNonce = startNonce;
            // Increase start nonce for following kernel execution.
            startNonce += launchWorkSize;
            resumeNonce = startNonce;
            nonceRangeExhausted = next.nonceRange && startNonce - next.startNonce >= next.nonceRange;
            if (nonceRangeExhausted)
                cllog << "Nonce range exhausted, waiting for new work";
        }

    }
    catch (cl::Error const& _e)
    {
        cleanup();
        throw std::runtime_error(ethCLErrorHelper("OpenCL Error", _e));
    }
    catch (...)
    {
        cleanup();
        throw;
    }
    cleanup();
}

void CLMiner::kick_miner() noexcept
{
    // Memory for abort Cannot be static because crashes on macOS.
    std::scoped_lock lock(m_abortMutex);
    if (m_kickEnabled.exchange(false, std::memory_order_relaxed))
    {
        static const uint32_t one = 1;
        try
        {
            m_abortqueue.enqueueWriteBuffer(
                m_searchBuffer, CL_TRUE, offsetof(SearchResults, abort), sizeof(one), &one);
        }
        catch (...)
        {}
    }
    m_new_work_signal.notify_one();
}

void CLMiner::enumDevices(std::map<std::string, DeviceDescriptor>& _DevicesCollection)
{
    // Load available platforms
    std::vector<cl::Platform> platforms = getPlatforms();
    if (platforms.empty())
        return;

    unsigned int dIdx = 0;
    for (unsigned int pIdx = 0; pIdx < platforms.size(); pIdx++)
    {
        std::string platformName = platforms.at(pIdx).getInfo<CL_PLATFORM_NAME>();
        ClPlatformTypeEnum platformType = ClPlatformTypeEnum::Unknown;
        if (platformName == "AMD Accelerated Parallel Processing")
            platformType = ClPlatformTypeEnum::Amd;
        else if (platformName == "Clover")
            platformType = ClPlatformTypeEnum::Clover;
        else if (platformName == "NVIDIA CUDA")
            platformType = ClPlatformTypeEnum::Nvidia;

        std::string platformVersion = platforms.at(pIdx).getInfo<CL_PLATFORM_VERSION>();
        unsigned int platformVersionMajor = std::stoi(platformVersion.substr(7, 1));
        unsigned int platformVersionMinor = std::stoi(platformVersion.substr(9, 1));

        dIdx = 0;
        std::vector<cl::Device> devices = getDevices(platforms, pIdx);
        for (auto const& device : devices)
        {
            DeviceTypeEnum clDeviceType = DeviceTypeEnum::Unknown;
            cl_device_type detectedType = device.getInfo<CL_DEVICE_TYPE>();
            if (detectedType & CL_DEVICE_TYPE_GPU)
                clDeviceType = DeviceTypeEnum::Gpu;
            else if (detectedType == CL_DEVICE_TYPE_CPU)
                clDeviceType = DeviceTypeEnum::Cpu;
            else if (detectedType == CL_DEVICE_TYPE_ACCELERATOR)
                clDeviceType = DeviceTypeEnum::Accelerator;

            const auto vendor = device.getInfo<CL_DEVICE_VENDOR_ID>();
            // Other AMD/NVIDIA runtimes use the generic kernel, without vendor intrinsics.
            if (platformType == ClPlatformTypeEnum::Unknown &&
                !isSupportedOpenCLGpu(detectedType, vendor))
            {
                ++dIdx;
                continue;
            }

            std::string uniqueId;
            DeviceDescriptor deviceDescriptor;

            if (clDeviceType == DeviceTypeEnum::Gpu)
            {
                uniqueId = openclDeviceId(device.get(), vendor, pIdx, dIdx);
            }
            else if (clDeviceType == DeviceTypeEnum::Cpu)
            {
                std::ostringstream s;
                s << "CPU:" << std::setfill('0') << std::setw(2) << std::hex << (pIdx + dIdx);
                uniqueId = s.str();
            }
            else
            {
                // We're not prepared (yet) to handle other platforms or types
                ++dIdx;
                continue;
            }

            const auto existing = _DevicesCollection.find(uniqueId);
            if (existing != _DevicesCollection.end())
            {
                // Do not replace a native runtime with a generic one for the same GPU.
                if (platformType == ClPlatformTypeEnum::Unknown && existing->second.clDetected &&
                    existing->second.clPlatformType != ClPlatformTypeEnum::Unknown)
                {
                    ++dIdx;
                    continue;
                }
                deviceDescriptor = existing->second;
            }
            else
                deviceDescriptor = DeviceDescriptor();

            // Fill the blanks by OpenCL means
            deviceDescriptor.name = device.getInfo<CL_DEVICE_NAME>();
            deviceDescriptor.type = clDeviceType;
            deviceDescriptor.uniqueId = uniqueId;
            deviceDescriptor.clDetected = true;
            deviceDescriptor.clVendorId = vendor;
            deviceDescriptor.clPlatformId = pIdx;
            deviceDescriptor.clPlatformName = platformName;
            deviceDescriptor.clPlatformType = platformType;
            deviceDescriptor.clPlatformVersion = platformVersion;
            deviceDescriptor.clPlatformVersionMajor = platformVersionMajor;
            deviceDescriptor.clPlatformVersionMinor = platformVersionMinor;
            deviceDescriptor.clDeviceOrdinal = dIdx;

            deviceDescriptor.clName = deviceDescriptor.name;
            deviceDescriptor.clDeviceVersion = device.getInfo<CL_DEVICE_VERSION>();
            deviceDescriptor.clDeviceVersionMajor = std::stoi(deviceDescriptor.clDeviceVersion.substr(7, 1));
            deviceDescriptor.clDeviceVersionMinor = std::stoi(deviceDescriptor.clDeviceVersion.substr(9, 1));
            deviceDescriptor.totalMemory = device.getInfo<CL_DEVICE_GLOBAL_MEM_SIZE>();
            deviceDescriptor.clMaxMemAlloc = device.getInfo<CL_DEVICE_MAX_MEM_ALLOC_SIZE>();
            deviceDescriptor.clMaxWorkGroup = device.getInfo<CL_DEVICE_MAX_WORK_GROUP_SIZE>();
            deviceDescriptor.clMaxComputeUnits = device.getInfo<CL_DEVICE_MAX_COMPUTE_UNITS>();

            // Apparently some 36 CU devices return a bogus 14!!!
            deviceDescriptor.clMaxComputeUnits =
                deviceDescriptor.clMaxComputeUnits == 14 ? 36 : deviceDescriptor.clMaxComputeUnits;

            // Is it an NVIDIA card ?
            if (platformType == ClPlatformTypeEnum::Nvidia)
            {
                size_t siz;
                clGetDeviceInfo(device.get(), CL_DEVICE_COMPUTE_CAPABILITY_MAJOR_NV,
                    sizeof(deviceDescriptor.clNvComputeMajor), &deviceDescriptor.clNvComputeMajor, &siz);
                clGetDeviceInfo(device.get(), CL_DEVICE_COMPUTE_CAPABILITY_MINOR_NV,
                    sizeof(deviceDescriptor.clNvComputeMinor), &deviceDescriptor.clNvComputeMinor, &siz);
                deviceDescriptor.clNvCompute = std::to_string(deviceDescriptor.clNvComputeMajor) + "." +
                                               std::to_string(deviceDescriptor.clNvComputeMinor);
            }

            // Upsert Devices Collection
            _DevicesCollection[uniqueId] = deviceDescriptor;
            ++dIdx;
        }
    }
}

bool CLMiner::initDevice()
{
    // LookUp device
    // Load available platforms
    std::vector<cl::Platform> platforms = getPlatforms();
    if (platforms.empty())
        return false;

    std::vector<cl::Device> devices = getDevices(platforms, m_deviceDescriptor.clPlatformId);
    if (devices.empty())
        return false;

    m_device = devices.at(m_deviceDescriptor.clDeviceOrdinal);

    // Keep subgroup exchanges limited to AMD until other vendors are validated.
    const std::string extensions = " " + m_device.getInfo<CL_DEVICE_EXTENSIONS>() + " ";
    m_useSubgroups = m_settings.subgroup &&
        (m_device.getInfo<CL_DEVICE_TYPE>() & CL_DEVICE_TYPE_GPU) &&
        m_device.getInfo<CL_DEVICE_VENDOR_ID>() == 0x1002 &&
        extensions.find(" cl_khr_subgroups ") != std::string::npos;
    m_useSubgroupShuffle = m_useSubgroups &&
        extensions.find(" cl_khr_subgroup_shuffle ") != std::string::npos;
    if (m_settings.subgroup && !m_useSubgroups)
        cllog << "Subgroup DAG-offset broadcasts unavailable for this device; using portable broadcasts";

    // create context
    m_context = cl::Context(m_device);
    m_queue = cl::CommandQueue(m_context, m_device);
    m_abortqueue = cl::CommandQueue(m_context, m_device);

    ETHCL_LOG("Creating buffers");
    // create buffer for header
    m_header = cl::Buffer(m_context, CL_MEM_READ_ONLY, 32);

    // create mining buffers
    m_searchBuffer = cl::Buffer(m_context, CL_MEM_READ_WRITE, sizeof(SearchResults));

    // Set Hardware Monitor Info
    if (m_deviceDescriptor.clPlatformType == ClPlatformTypeEnum::Nvidia)
    {
        m_hwmoninfo.deviceType = HwMonitorInfoType::NVIDIA;
        m_hwmoninfo.devicePciId = m_deviceDescriptor.uniqueId;
        m_hwmoninfo.deviceIndex = -1;  // Will be later on mapped by nvml (see Farm() constructor)
    }
    else if (m_deviceDescriptor.clPlatformType == ClPlatformTypeEnum::Amd)
    {
        m_hwmoninfo.deviceType = HwMonitorInfoType::AMD;
        m_hwmoninfo.devicePciId = m_deviceDescriptor.uniqueId;
        m_hwmoninfo.deviceIndex = -1;  // Will be later on mapped by nvml (see Farm() constructor)
    }
    else if (m_deviceDescriptor.clPlatformType == ClPlatformTypeEnum::Clover ||
             m_deviceDescriptor.clPlatformType == ClPlatformTypeEnum::Unknown)
    {
        m_hwmoninfo.deviceType = HwMonitorInfoType::UNKNOWN;
        m_hwmoninfo.devicePciId = m_deviceDescriptor.uniqueId;
        m_hwmoninfo.deviceIndex = -1;  // Will be later on mapped by nvml (see Farm() constructor)
    }
    else
    {
        // Don't know what to do with this
        cllog << "Unrecognized Platform";
        return false;
    }

    if (m_deviceDescriptor.clPlatformVersionMajor == 1 &&
        (m_deviceDescriptor.clPlatformVersionMinor == 0 || m_deviceDescriptor.clPlatformVersionMinor == 1))
    {
        if (m_deviceDescriptor.clPlatformType == ClPlatformTypeEnum::Clover)
        {
            cllog << "OpenCL " << m_deviceDescriptor.clPlatformVersion
                  << " not supported, but platform Clover might work nevertheless. USE AT OWN RISK!";
        }
        else
        {
            cllog << "OpenCL " << m_deviceDescriptor.clPlatformVersion
                  << " not supported. Minimum required version is 1.2";
            throw std::runtime_error("OpenCL 1.2 required");
        }
    }

    std::ostringstream s;
    s << "Using PciId : " << m_deviceDescriptor.uniqueId << " " << m_deviceDescriptor.clName;

    if (!m_deviceDescriptor.clNvCompute.empty())
        s << " (Compute " + m_deviceDescriptor.clNvCompute + ")";
    else
        s << " " << m_deviceDescriptor.clDeviceVersion;

    s << " Memory : " << dev::getFormattedMemory((double)m_deviceDescriptor.totalMemory);
    cllog << s.str();

    if ((m_deviceDescriptor.clPlatformType == ClPlatformTypeEnum::Amd) &&
        (m_deviceDescriptor.clMaxComputeUnits != 36))
    {
        uint64_t adjustedWorkSize =
            (uint64_t{m_settings.globalWorkSize} * m_deviceDescriptor.clMaxComputeUnits) / 36;
        // make sure that global work size is evenly divisible by the local workgroup size
        if (adjustedWorkSize % m_settings.localWorkSize != 0)
            adjustedWorkSize =
                ((adjustedWorkSize / m_settings.localWorkSize) + 1) * m_settings.localWorkSize;
        m_settings.globalWorkSize = checkedGlobalWorkSize(adjustedWorkSize);
        cnote << "Adjusting CL work multiplier for " << m_deviceDescriptor.clMaxComputeUnits
              << " CUs. Adjusted work multiplier: " << m_settings.globalWorkSize / m_settings.localWorkSize;
    }

#ifndef __clang__
    if (!m_deviceDescriptor.clNvCompute.empty())
    {
        m_computeCapability = m_deviceDescriptor.clNvComputeMajor * 10 + m_deviceDescriptor.clNvComputeMinor;
        int maxregs = m_computeCapability >= 35 ? 72 : 63;
        sprintf(m_options, "-cl-nv-maxrregcount=%d", maxregs);
    }
#endif

    return true;
}

bool CLMiner::initEpoch_internal(WorkPackage const& _work)
{
    auto startInit = std::chrono::steady_clock::now();
    size_t RequiredMemory = (m_epochContext->full_dataset_size + m_epochContext->light_cache_size);

    // Check whether the current device has sufficient memory every time we recreate the dag
    if (m_deviceDescriptor.totalMemory < RequiredMemory)
    {
        cllog << "Epoch " << m_epochContext->epoch_number << " requires "
              << dev::getFormattedMemory((double)RequiredMemory) << " memory. Only "
              << dev::getFormattedMemory((double)m_deviceDescriptor.totalMemory) << " available on device.";
        pause(MinerPauseEnum::PauseDueToInsufficientMemory, _work);
        return false;
    }

    cllog << "Generating DAG + Light : " << dev::getFormattedMemory((double)RequiredMemory);

    try
    {
        m_dagItems = m_epochContext->full_dataset_num_items;

        // create buffer for dag
        try
        {
            cllog << "Creating light cache buffer, size: "
                  << dev::getFormattedMemory((double)m_epochContext->light_cache_size);
            delete m_light;
            m_light = nullptr;
            m_light = new cl::Buffer(m_context, CL_MEM_READ_ONLY, m_epochContext->light_cache_size);
            cllog << "Creating DAG buffer, size: " << dev::getFormattedMemory((double)m_epochContext->full_dataset_size)
                  << ", free: " << dev::getFormattedMemory((double)(m_deviceDescriptor.totalMemory - RequiredMemory));
            delete m_dag;
            m_dag = nullptr;
            m_dag = new cl::Buffer(m_context, CL_MEM_READ_WRITE, m_epochContext->full_dataset_size);
            cllog << "Loading kernels";

            m_dagKernel = cl::Kernel(m_program, "ethash_calculate_dag_item");

            cllog << "Writing light cache buffer";
            m_queue.enqueueWriteBuffer(
                *m_light, CL_TRUE, 0, m_epochContext->light_cache_size, m_epochContext->light_cache);
        }
        catch (cl::Error const& err)
        {
            cwarn << ethCLErrorHelper("Creating DAG buffer failed", err);
            pause(MinerPauseEnum::PauseDueToInitEpochError, _work);
            return false;
        }
        // GPU DAG buffer to kernel
        m_searchKernel.setArg(2, *m_dag);

        m_dagKernel.setArg(1, *m_light);
        m_dagKernel.setArg(2, *m_dag);
        m_dagKernel.setArg(3, -1);

        const uint32_t workItems = m_dagItems * 2;  // GPU computes partial 512-bit DAG items.

        uint32_t start;
        const uint32_t chunk = 10000 * m_settings.localWorkSize;
        for (start = 0; start <= workItems - chunk; start += chunk)
        {
            m_dagKernel.setArg(0, start);
            m_queue.enqueueNDRangeKernel(m_dagKernel, cl::NullRange, chunk, m_settings.localWorkSize);
        }
        if (start < workItems)
        {
            uint32_t groupsLeft = workItems - start;
            groupsLeft = (groupsLeft + m_settings.localWorkSize - 1) / m_settings.localWorkSize;
            m_dagKernel.setArg(0, start);
            m_queue.enqueueNDRangeKernel(
                m_dagKernel, cl::NullRange, groupsLeft * m_settings.localWorkSize, m_settings.localWorkSize);
        }
        m_queue.finish();

        delete m_light;
        m_light = nullptr;

        auto dagTime =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - startInit);
        cllog << dev::getFormattedMemory((double)m_epochContext->full_dataset_size) << " of DAG data generated in "
              << dagTime.count() << " ms.";
    }
    catch (cl::Error const& err)
    {
        cllog << ethCLErrorHelper("OpenCL init failed", err);
        pause(MinerPauseEnum::PauseDueToInitEpochError, _work);
        return false;
    }
    return true;
}

void CLMiner::asyncCompile(uint64_t period, std::shared_ptr<ethash::epoch_context> epochContext)
{
    auto saveName = getThreadName();
    setThreadName(name().c_str());
    if (!dropThreadPriority())
        cllog << "Unable to lower compiler priority.";

    m_kernelReady = compileKernel(period, epochContext, m_nextProgram, m_nextSearchKernel);

    setThreadName(saveName.c_str());
}

bool CLMiner::compileKernel(uint64_t period_seed,
    std::shared_ptr<ethash::epoch_context> const& epochContext, cl::Program& program, cl::Kernel& searchKernel)
{
    std::string code = progpow::getKern(period_seed, progpow::kernel_type::OpenCL);
    code += std::string(CLMiner_kernel);

    addDefinition(code, "GROUP_SIZE", m_settings.localWorkSize);
    addDefinition(code, "FIROPOW_CL_INLINE_MIX", m_settings.inlineMix);
    addDefinition(code, "FIROPOW_CL_SUBGROUP", m_useSubgroups);
    addDefinition(code, "FIROPOW_CL_SUBGROUP_SHUFFLE", m_useSubgroupShuffle);
    addDefinition(code, "ACCESSES", 64);
    addDefinition(code, "LIGHT_WORDS", epochContext->light_cache_num_items);
    addDefinition(code, "DAG_NODES", epochContext->full_dataset_num_items * 2);
    addDefinition(code, "PROGPOW_DAG_ELEMENTS", epochContext->full_dataset_num_items / 2);

    addDefinition(code, "MAX_OUTPUTS", c_maxSearchResults);
    int platform = 0;
    switch (m_deviceDescriptor.clPlatformType)
    {
    case ClPlatformTypeEnum::Nvidia:
        platform = 1;
        break;
    case ClPlatformTypeEnum::Amd:
        platform = 2;
        break;
    case ClPlatformTypeEnum::Clover:
        platform = 3;
        break;
    default:
        break;
    }
    addDefinition(code, "PLATFORM", platform);
    addDefinition(code, "COMPUTE", m_computeCapability);

    if (m_deviceDescriptor.clPlatformType == ClPlatformTypeEnum::Clover)
        addDefinition(code, "LEGACY", 1);

#ifdef DEV_BUILD
    std::string tmpDir;
#ifdef _WIN32
    if (const char* temp = getenv("TEMP"))
        tmpDir = temp;
    else
        tmpDir = ".";
#else
    tmpDir = "/tmp";
#endif
    tmpDir.append("/kernel.");
    tmpDir.append(std::to_string(Index()));
    tmpDir.append(".");
    tmpDir.append(std::to_string(period_seed));
    tmpDir.append(".cl");
    cllog << "Dumping " << tmpDir;
    std::ofstream write;
    write.open(tmpDir);
    write << code;
    write.close();
#endif

    // create miner OpenCL program
    cl::Program::Sources sources{code.data()};
    program = cl::Program(m_context, sources);
    try
    {
        const std::string options = std::string(m_options) + (m_useSubgroups ? " -cl-std=CL2.0" : "");
        program.build({m_device}, options.c_str());
    }
    catch (cl::BuildError const& buildErr)
    {
        cwarn << "OpenCL kernel build log:\n" << program.getBuildInfo<CL_PROGRAM_BUILD_LOG>(m_device);
        cwarn << "OpenCL kernel build error (" << buildErr.err() << "):\n" << buildErr.what();
        if (m_useSubgroupShuffle)
        {
            cwarn << "Disabling subgroup shuffles and retrying subgroup broadcasts";
            m_useSubgroupShuffle = false;
            return compileKernel(period_seed, epochContext, program, searchKernel);
        }
        if (m_useSubgroups)
        {
            cwarn << "Disabling subgroup DAG-offset broadcasts and retrying the portable kernel";
            m_useSubgroups = false;
            return compileKernel(period_seed, epochContext, program, searchKernel);
        }
        if (m_settings.inlineMix)
        {
            cwarn << "Disabling OpenCL helper inlining and retrying the legacy mix kernel";
            m_settings.inlineMix = false;
            return compileKernel(period_seed, epochContext, program, searchKernel);
        }
        return false;
    }
    searchKernel = cl::Kernel(program, "ethash_search");

    searchKernel.setArg(1, m_header);
    searchKernel.setArg(5, 0);

    cllog << "Pre-compiled period " << period_seed << " OpenCL ProgPow kernel"
          << (m_useSubgroupShuffle ? " (subgroup shuffles with lane-layout fallback)" :
                  m_useSubgroups ? " (subgroup broadcasts with lane-layout fallback)" : "");
    return true;
}
