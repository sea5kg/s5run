/**********************************************************************************
 *
 *            ░░░░░░░
 *           ░██▓▓▓▓▒
 *  ░▓▓▓▓▓▓░ ░█▓░░░    ▓▓▒▓█ ▒█▒   ██░ ░▓▓▒▓██▓
 *  ▒█▓░░░░░ ▒██▓▓▓█▓  ██▓   ▓█▓   ██░ ▒██░  ▓█▒
 *   ░▒▓▓██▒       ██▒ ██░   ▓█▓   ██░ ▒█▓   ▓█▒
 *  ▒▓▒░░▒█▓ ▒█▓▒▒▓█▓  ██░   ▒██▒░▒██░ ▒█▓   ▓█▒
 *   ░▒▒▒▒░   ░▒▒▒▒░   ▒▒░    ░▒▒▒ ▒▒░ ░▒▒   ░▒░
 *
 * MIT License
 *
 * Copyright (c) 2026 Evgenii Sopov
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * Original repository: https://github.com/sea5kg/s5run
 *
 ***********************************************************************************/

// Unit test for the script execution timeout (interrupt handler).

#include "engine/s5run_engine.h"

#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <string>

#define CHECK(cond) do { \
    if (!(cond)) { \
      std::fprintf(stderr, "CHECK failed: %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      throw std::runtime_error("check failed: " #cond); \
    } \
  } while (0)

using engine::ExecResult;

static long elapsed_ms(const std::chrono::steady_clock::time_point &start) {
  return static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(
                               std::chrono::steady_clock::now() - start).count());
}

static void test_fast_script_is_not_affected() {
  std::fprintf(stderr, "== engine timeout: fast script\n");
  auto eng = engine::make_quickjs_engine();
  eng->set_script_timeout_ms(1000);
  ExecResult res = eng->execute("function main() { return 6 * 7; }", "main", {});
  CHECK(res.ok);
  CHECK(res.value.is_int());
  CHECK(res.value.as_int() == 42);
  std::fprintf(stderr, "  PASS\n");
}

static void test_infinite_loop_is_interrupted() {
  std::fprintf(stderr, "== engine timeout: infinite loop in entry\n");
  auto eng = engine::make_quickjs_engine();
  eng->set_script_timeout_ms(200);
  auto start = std::chrono::steady_clock::now();
  ExecResult res = eng->execute("function main() { while (true) {} }", "main", {});
  long ms = elapsed_ms(start);
  std::fprintf(stderr, "  interrupted after %ld ms: %s\n", ms, res.error.c_str());
  CHECK(!res.ok);
  CHECK(res.error.find("timed out after 200 ms") != std::string::npos);
  CHECK(res.error.find("(<script>:1:") != std::string::npos);
  CHECK(ms >= 150);
  CHECK(ms < 5000);
  std::fprintf(stderr, "  PASS\n");
}

static void test_top_level_code_is_interrupted() {
  std::fprintf(stderr, "== engine timeout: infinite loop at top level\n");
  auto eng = engine::make_quickjs_engine();
  eng->set_script_timeout_ms(200);
  ExecResult res = eng->execute("while (true) {}", "main", {});
  CHECK(!res.ok);
  CHECK(res.error.find("timed out after 200 ms") != std::string::npos);
  std::fprintf(stderr, "  PASS\n");
}

static void test_try_catch_cannot_swallow_interruption() {
  std::fprintf(stderr, "== engine timeout: try/catch cannot swallow it\n");
  auto eng = engine::make_quickjs_engine();
  eng->set_script_timeout_ms(200);
  ExecResult res = eng->execute(
      "function main() { try { while (true) {} } catch (e) { return 'swallowed'; } }",
      "main", {});
  CHECK(!res.ok);
  CHECK(res.error.find("timed out after 200 ms") != std::string::npos);
  std::fprintf(stderr, "  PASS\n");
}

static void test_regexp_backtracking_is_interrupted() {
  std::fprintf(stderr, "== engine timeout: regexp backtracking\n");
  auto eng = engine::make_quickjs_engine();
  eng->set_script_timeout_ms(200);
  ExecResult res = eng->execute(
      "function main() { return /(a+)+$/.test('aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab'); }",
      "main", {});
  CHECK(!res.ok);
  CHECK(res.error.find("timed out after 200 ms") != std::string::npos);
  std::fprintf(stderr, "  PASS\n");
}

static void test_engine_reusable_after_timeout() {
  std::fprintf(stderr, "== engine timeout: engine reusable afterwards\n");
  auto eng = engine::make_quickjs_engine();
  eng->set_script_timeout_ms(200);
  ExecResult bad = eng->execute("function main() { while (true) {} }", "main", {});
  CHECK(!bad.ok);
  ExecResult good = eng->execute("function main() { return 'ok'; }", "main", {});
  std::fprintf(stderr, "  second run: ok=%d error=[%s]\n", good.ok ? 1 : 0, good.error.c_str());
  CHECK(good.ok);
  CHECK(good.value.is_string());
  CHECK(good.value.as_string() == "ok");
  std::fprintf(stderr, "  PASS\n");
}

static void test_timeout_can_be_changed() {
  std::fprintf(stderr, "== engine timeout: setter\n");
  auto eng = engine::make_quickjs_engine();
  bool thrown = false;
  try {
    eng->set_script_timeout_ms(0);
  } catch (const std::exception &) {
    thrown = true;
  }
  CHECK(thrown);
  eng->set_script_timeout_ms(3000);
  ExecResult res = eng->execute("function main() { var t = Date.now(); while (Date.now() - t < 600) {} return 1; }",
                                "main", {});
  std::fprintf(stderr, "  600ms script with 3000ms limit: ok=%d\n", res.ok ? 1 : 0);
  CHECK(res.ok);
  std::fprintf(stderr, "  PASS\n");
}

int main() {
  try {
    test_fast_script_is_not_affected();
    test_infinite_loop_is_interrupted();
    test_top_level_code_is_interrupted();
    test_try_catch_cannot_swallow_interruption();
    test_regexp_backtracking_is_interrupted();
    test_engine_reusable_after_timeout();
    test_timeout_can_be_changed();
  } catch (const std::exception &e) {
    std::fprintf(stderr, "!!! FAIL: %s\n", e.what());
    return 1;
  }
  std::printf("test_engine_timeout: all tests passed\n");
  return 0;
}
