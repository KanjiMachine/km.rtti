//!
//! @file   main.cc
//! @author KanjiMachine
//! @brief  RTTI unit tests program entry point.
//!

// KM.Test
#include <KM/Test/LogDevice.h>
#include <KM/Test/Test.h>

// C++
#include <iomanip>
#include <iostream>
#include <string>
#include <tuple>
#include <vector>

class LogDevice : public km::test::ILogDevice
{
  // ILogDevice
  virtual void Log(std::string_view t_message) override
  {
    std::cout << "- " << t_message << std::endl;
  }
  // ~ILogDevice
};

int main(int t_argc, char** t_pArgv)
{
  LogDevice logDevice;

  int testCount = 0;
  int successfulTests = 0;
  std::vector<std::tuple<std::string, const char*, int>> failedTests;

  for (const km::test::Record& test : km::test::getTests())
  {
    ++testCount;
    bool isSuccessful = false;
    const char* szFailureFileName = __FILE__;
    int failureLineNumber = __LINE__;
    std::cout << "Running test '" << test.name << "'..." << std::endl;
    std::shared_ptr<km::test::Test> pTest = test.fnFactory(&logDevice);
    if (pTest)
    {
      isSuccessful = pTest->Run("", szFailureFileName, failureLineNumber);
    }
    if (isSuccessful)
    {
      ++successfulTests;
      std::cout << "Test '" << test.name << "' SUCCEEDED.\n" << std::endl;
    }
    else
    {
      failedTests.emplace_back(test.name, szFailureFileName, failureLineNumber);
      std::cout << "Test '" << test.name << "' FAILED at file '" << szFailureFileName << "', line " << failureLineNumber << ".\n" << std::endl;
    }
  }

  const float successRate = ((testCount > 0) ? (float(successfulTests) / float(testCount)) : 1.f) * 100.f;

  std::cout << "All tests have been run. Here are some stats:\n"
    "  Successful tests: " << successfulTests << "/" << testCount << "\n"
    "  Success rate: " << std::setprecision(2) << std::fixed << successRate << "%\n";

  if (!failedTests.empty())
  {
    std::cout << "The following tests have failed:\n";
    for (const auto& failedTest : failedTests)
    {
      std::cout << "- '" << std::get<0>(failedTest) << "'\n    File '" << std::get<1>(failedTest) << "', line " << std::get<2>(failedTest) << "\n";
    }
  }

  std::cout.flush();

  return (successfulTests < testCount) ? 1 : 0;
}
