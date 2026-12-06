#include "framework.h"
#include "shim/Arduino.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

std::vector<TestCase> &testRegistry() {
  static std::vector<TestCase> reg;
  return reg;
}

int gAssertCount = 0;
static std::vector<std::string> gFailures;
static bool gCurrentKnownFailing = false;
static std::string gCurrentKnownIssue;

void testFail(const char *file, int line, const std::string &msg) {
  const char *base = strrchr(file, '/');
  const char *baseWin = strrchr(file, '\\');
  if (baseWin && (!base || baseWin > base)) base = baseWin;
  std::ostringstream os;
  os << (base ? base + 1 : file) << ":" << line << ": " << msg;
  gFailures.push_back(os.str());
}

void testSkip(const char *file, int line, const std::string &msg) {
  const char *base = strrchr(file, '/');
  const char *baseWin = strrchr(file, '\\');
  if (baseWin && (!base || baseWin > base)) base = baseWin;
  std::ostringstream os;
  os << (base ? base + 1 : file) << ":" << line << ": " << msg;
  throw TestSkip{os.str()};
}

void testMarkKnownFailing(const char *issue) {
  gCurrentKnownFailing = true;
  gCurrentKnownIssue = issue ? issue : "";
}

int main(int argc, char **argv) {
  const char *filter = argc > 1 ? argv[1] : 0;
  const char *envFilter = std::getenv("TEST_FILTER");
  mockSerialSilence(true);

  int passed = 0, failed = 0, skipped = 0, filtered = 0, xfail = 0, xpass = 0;
  std::string lastSuite;
  std::vector<std::string> failedNames;
  std::vector<std::string> skippedNames;
  std::vector<std::string> knownIssues;
  std::vector<std::string> fixedIssues;

  for (size_t i = 0; i < testRegistry().size(); i++) {
    TestCase &tc = testRegistry()[i];
    std::string full = tc.suite + "." + tc.name;
    if (!testMatchesPrefix(full, envFilter)) { filtered++; continue; }
    if (filter && full.find(filter) == std::string::npos) { filtered++; continue; }
    if (tc.suite != lastSuite) {
      printf("\n\033[1m%s\033[0m\n", tc.suite.c_str());
      lastSuite = tc.suite;
    }
    gFailures.clear();
    gCurrentKnownFailing = tc.knownIssue;
    gCurrentKnownIssue = tc.note;
    // estado limpio para cada test
    mockSetMillis(0);
    mockClearForcedRandom();
    randomSeed(0xC0FFEE);
    bool wasSkipped = false;
    std::string skipMsg;
    try {
      tc.fn();
    } catch (const TestSkip &s) {
      wasSkipped = true;
      skipMsg = s.msg;
    }
    if (wasSkipped && gFailures.empty()) {
      printf("  \033[33mSKIP\033[0m %s  -- %s\n", tc.name.c_str(), skipMsg.c_str());
      skipped++;
      skippedNames.push_back(full + ": " + skipMsg);
      continue;
    }
    if (gCurrentKnownFailing) {
      if (gFailures.empty()) {
        printf("  \033[33mXPASS\033[0m %s  (passou, remova a marca: %s)\n",
               tc.name.c_str(), gCurrentKnownIssue.c_str());
        xpass++;
        fixedIssues.push_back(full + (gCurrentKnownIssue.empty() ? "" : ": " + gCurrentKnownIssue));
      } else {
        printf("  \033[33mKNOWN\033[0m %s  -- %s\n", tc.name.c_str(), gCurrentKnownIssue.c_str());
        for (size_t j = 0; j < gFailures.size(); j++)
          printf("        %s\n", gFailures[j].c_str());
        xfail++;
        knownIssues.push_back(full + ": " + gCurrentKnownIssue);
      }
      continue;
    }
    if (gFailures.empty()) {
      printf("  \033[32mok\033[0m   %s\n", tc.name.c_str());
      passed++;
    } else {
      printf("  \033[31mFAIL\033[0m %s\n", tc.name.c_str());
      for (size_t j = 0; j < gFailures.size(); j++)
        printf("        %s\n", gFailures[j].c_str());
      failed++;
      failedNames.push_back(full);
    }
  }

  printf("\n----------------------------------------\n");
  printf("%d tests, %d asserts, %d passed, %d failed",
         passed + failed + skipped + xfail + xpass,
         gAssertCount, passed, failed);
  if (skipped) printf(", %d pulados", skipped);
  if (xfail) printf(", %d falhas conhecidas", xfail);
  if (xpass) printf(", %d bugs ya arreglados", xpass);
  if (filtered) printf(", %d filtrados", filtered);
  printf("\n");
  if (failed) {
    printf("\nFallos:\n");
    for (size_t i = 0; i < failedNames.size(); i++) printf("  - %s\n", failedNames[i].c_str());
  }
  if (skipped) {
    printf("\nPulados (ASSUME):\n");
    for (size_t i = 0; i < skippedNames.size(); i++) printf("  - %s\n", skippedNames[i].c_str());
  }
  if (xfail) {
    printf("\nFalhas conhecidas (nao rompem a suite):\n");
    for (size_t i = 0; i < knownIssues.size(); i++) printf("  - %s\n", knownIssues[i].c_str());
  }
  if (xpass) {
    printf("\nMarcas de falha conhecida que ja passaram (remova a marca):\n");
    for (size_t i = 0; i < fixedIssues.size(); i++) printf("  - %s\n", fixedIssues[i].c_str());
  }
  return failed ? 1 : 0;
}
