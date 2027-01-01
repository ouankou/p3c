// AST JSON has the same results with one and with several threads.
#include "rose.h"
#include "sageAstJsonPrivate.h"

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Rose::AstJson;

namespace {

void require(bool condition, const std::string &message) {
  if (!condition)
    throw std::runtime_error(message);
}

template <typename Function> std::string failureOf(const Function &function) {
  try {
    function();
  } catch (const std::exception &failure) {
    return failure.what();
  }
  return "";
}

void everyIndexIsProcessedOnce() {
  for (unsigned threads : {1u, 2u, 3u, 8u, 40u}) {
    for (size_t count : {0, 1, 6, 7, 8, 700, 1001}) {
      std::vector<int> processed(count);
      processInParts(count, 7, threads, [&](size_t first, size_t end) {
        require(first % 7 == 0 && first < end && end <= count &&
                    (end - first == 7 || end == count),
                "wrong part");
        for (size_t index = first; index < end; ++index)
          ++processed[index];
      });
      require(processed == std::vector<int>(count, 1),
              "an index isn't processed exactly once");
    }
  }
}

// Two parts that wait for each other need two threads.
void partsRunAtTheSameTime() {
  std::mutex mutex;
  std::condition_variable changed;
  int started = 0;
  processInParts(2, 1, 2, [&](size_t, size_t) {
    std::unique_lock<std::mutex> lock(mutex);
    ++started;
    changed.notify_all();
    require(changed.wait_for(lock, std::chrono::minutes(2),
                             [&] { return started == 2; }),
            "there is only one thread");
  });
}

void firstFailureIsReported() {
  for (unsigned threads : {1u, 2u, 8u}) {
    for (int run = 0; run < 200; ++run) {
      const std::string failure = failureOf([&] {
        processInParts(400, 4, threads, [](size_t first, size_t) {
          if (first == 24 || first == 28 || first > 100)
            throw std::runtime_error("part " + std::to_string(first));
        });
      });
      require(failure == "part 24", "another failure is reported: " + failure);
    }
  }
}

void numbersOfThreadsAreChecked() {
  require(numberOfThreads("1") == 1 && numberOfThreads("12") == 12,
          "a number of threads is misread");
  for (const char *value :
       {"", "0", "-1", "+2", " 2", "2 ", "2x", "0x2", "99999999999999999999"})
    require(failureOf([&] { numberOfThreads(value); }) ==
                "AST JSON needs a positive number of threads: '" +
                    std::string(value) + "'",
            "a wrong number of threads is accepted");
}

std::string exported(SgSourceFile *file, unsigned threads) {
  return buildJson(file, Checkpoint::PreOmpConstruction, file, nullptr, nullptr,
                   threads);
}

// Two broken records: the first one is reported.
void firstBrokenRecordIsReported(std::string json) {
  const std::string key = "\"kind\": \"SgInitializedName\"";
  const size_t first = json.find(key);
  const size_t last = json.rfind(key);
  require(first != std::string::npos && last - first > json.size() / 3,
          "the input has too few names");
  json.replace(last, key.size(), "\"last\": \"broken\"");
  json.replace(first, key.size(), "\"kind\": \"SgBroken\"");
  for (unsigned threads : {1u, 2u, 8u}) {
    for (int run = 0; run < 10; ++run) {
      const std::string failure = failureOf(
          [&] { parseAstFileJson(json, "pre-omp-construction", threads); });
      require(failure == "AST JSON node kind and variant disagree",
              "another broken record is reported: " + failure);
    }
  }
}

} // namespace

int main(int argc, char **argv) {
  // Sage's nodes can't be made or deleted while threads may read the AST.
  const std::string mode = argc > 1 ? argv[1] : "";
  if (mode == "--new_node") {
    processInParts(1, 1, 1, [](size_t, size_t) { new SgNullStatement(); });
    return 0;
  }
  if (mode == "--deleted_node") {
    auto *statement = new SgNullStatement();
    processInParts(1, 1, 1, [=](size_t, size_t) { delete statement; });
    return 0;
  }

  everyIndexIsProcessedOnce();
  partsRunAtTheSameTime();
  firstFailureIsReported();
  numbersOfThreadsAreChecked();

  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr && project->numberOfFiles() == 1);
  SgSourceFile *file = isSgSourceFile((*project)[0]);
  ROSE_ASSERT(file != nullptr);

  const std::string json = exported(file, 1);
  const size_t nodes = numberOfNodes();
  for (unsigned threads : {2u, 8u, 8u, 8u}) {
    require(exported(file, threads) == json,
            "the JSON depends on the number of threads");
    require(numberOfNodes() == nodes, "the export has changed the AST");
  }
  firstBrokenRecordIsReported(json);

  const AstFileRecord ast = parseAstFileJson(json, "pre-omp-construction", 8);
  const SgNode *restored = reconstructSourceFile(ast, file, nullptr, 8);
  require(restored != nullptr && restored != file, "the file isn't restored");

  Options options = optionsFromCommandLine(file);
  require(options.threads == 3, "the option for the threads is ignored");
  for (unsigned threads : {1u, 3u, 8u}) {
    options.threads = threads;
    file = roundTripSourceFile(file, Checkpoint::PreOmpConstruction, options);
    ROSE_ASSERT(file != nullptr);
  }
  AstTests::runAllTests(project);
  return backend(project);
}
