// Host-side checks for the settings parser and validator:
//   g++ -std=c++17 -Wall -Wextra -I powerone test/test_settings.cpp powerone/settings.cpp -o /tmp/test_settings && /tmp/test_settings
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <string>

#include "settings.h"

namespace {

RuntimeSettings base() {
  RuntimeSettings r;
  strcpy(r.ssid, "HomeNet");
  strcpy(r.pass, "secret1234");
  r.pollFastMs = 2000;
  r.pollSlowMs = 300000;
  return r;
}

SettingsPatch parseOk(const char* body) {
  SettingsPatch patch;
  bool ok = parseSettingsJson(body, patch);
  assert(ok);
  return patch;
}

SettingsPatch patchOf(const char* ssid, const char* pass, uint32_t fast, uint32_t slow) {
  SettingsPatch p;
  if (ssid) { strcpy(p.ssid, ssid); p.hasSsid = true; }
  if (pass) { strcpy(p.pass, pass); p.hasPass = true; }
  if (fast) { p.fastMs = fast; p.hasFast = true; }
  if (slow) { p.slowMs = slow; p.hasSlow = true; }
  return p;
}

void test_parse() {
  SettingsPatch p = parseOk(R"({"ssid":"Cafe Bar","pass":"topsecret9","fastMs":1500,"slowMs":60000})");
  assert(p.hasSsid && !strcmp(p.ssid, "Cafe Bar"));
  assert(p.hasPass && !strcmp(p.pass, "topsecret9"));
  assert(p.hasFast && p.fastMs == 1500);
  assert(p.hasSlow && p.slowMs == 60000);

  // Whitespace, key order, unknown keys, null/bool values ignored.
  p = parseOk(R"({"slowMs": 90000, "junk": true, "nothing": null })");
  assert(p.hasSlow && p.slowMs == 90000 && !p.hasSsid && !p.hasPass && !p.hasFast);

  // Nested values are rejected: the firmware only accepts a flat object.
  assert(!parseSettingsJson(R"({"a":[1]})", p));
  assert(!parseSettingsJson(R"({"a":{"b":1}})", p));

  // Empty strings parse; apply decides keep-vs-invalid.
  p = parseOk(R"({"ssid":"","pass":""})");
  assert(p.hasSsid && p.hasPass && !p.ssid[0] && !p.pass[0]);

  // Escapes.
  p = parseOk(R"({"ssid":"a\\b\"c\td"})");
  assert(!strcmp(p.ssid, "a\\b\"c\td"));

  // Type errors and malformed bodies.
  assert(!parseSettingsJson(R"({"fastMs":"2000"})", p));   // string where number wanted
  assert(!parseSettingsJson(R"({"ssid":2000})", p));       // number where string wanted
  assert(parseSettingsJson("{}", p));                      // empty object: valid, no fields
  assert(!parseSettingsJson("", p));
  assert(!parseSettingsJson("[1,2]", p));
  assert(!parseSettingsJson(R"({"ssid":"unterminated)", p));
  assert(!parseSettingsJson(R"({"ssid":"x",})", p));
  assert(!parseSettingsJson(R"({"ssid":"x" "fastMs":1})", p));   // missing comma
  assert(!parseSettingsJson(R"({"ssid":"x"}) trailing)", p));    // trailing junk
  assert(!parseSettingsJson("{\"ssid\":\"a\x1b" "b\"}", p));       // raw control byte in string
  assert(!parseSettingsJson(R"({"ssid":"\u00e9"})" "\x80", p)); // trailing byte after object
  assert(!parseSettingsJson(R"({"ssid":"\u00e9"})", p));          // \u escapes not accepted
  assert(!parseSettingsJson(R"({"fastMs":18446744073709551616})", p));  // > u32

  // Long strings are rejected at parse time, against each field's own size:
  // ssid caps at 32 bytes, pass at 64.
  std::string ssid40 = std::string(R"({"ssid":")") + std::string(40, 'x') + R"("})";
  assert(!parseSettingsJson(ssid40.c_str(), p));
  std::string ssid32 = std::string(R"({"ssid":")") + std::string(32, 'x') + R"("})";
  p = parseOk(ssid32.c_str());
  assert(strlen(p.ssid) == 32);
  std::string pass65 = std::string(R"({"pass":")") + std::string(65, 'y') + R"("})";
  assert(!parseSettingsJson(pass65.c_str(), p));

  // Malformed inputs that must fail fast, never loop or hang.
  assert(!parseSettingsJson("{:x", p));
  assert(!parseSettingsJson("{\"a\"", p));
  assert(!parseSettingsJson("{,", p));
  assert(!parseSettingsJson(R"({"ssid":"x"}:1)", p));

  // A parse clears previous state from the same patch object.
  p = parseOk(R"({"fastMs":1000})");
  assert(p.hasFast);
  p = parseOk("{}");
  assert(!p.hasFast && !p.hasSsid && !p.hasPass && !p.hasSlow && p.fastMs == 0);

  printf("settings parse: ok\n");
}

void test_apply() {
  RuntimeSettings cur = base(), next;
  const char* err = "";

  // No-op patch keeps everything (idempotent).
  assert(applySettingsPatch(cur, SettingsPatch{}, next, &err));
  assert(!strcmp(next.ssid, "HomeNet") && next.pollFastMs == 2000);

  // An empty pass means keep; an empty ssid is a user error and rejected.
  assert(applySettingsPatch(cur, patchOf("HomeNet", "", 0, 0), next, &err));
  assert(!strcmp(next.ssid, "HomeNet") && !strcmp(next.pass, "secret1234"));
  assert(applySettingsPatch(cur, patchOf(nullptr, "", 0, 0), next, &err));
  assert(!strcmp(next.pass, "secret1234"));
  assert(!applySettingsPatch(cur, patchOf("", nullptr, 0, 0), next, &err));

  // Normal change.
  assert(applySettingsPatch(cur, patchOf("Other", "newpass123", 5000, 600000), next, &err));
  assert(!strcmp(next.ssid, "Other") && !strcmp(next.pass, "newpass123"));
  assert(next.pollFastMs == 5000 && next.pollSlowMs == 600000);

  // Password too short / too long.
  assert(!applySettingsPatch(cur, patchOf(nullptr, "short12", 0, 0), next, &err));
  char p65[66];
  memset(p65, 'a', 65);
  p65[65] = 0;
  assert(!applySettingsPatch(cur, patchOf(nullptr, p65, 0, 0), next, &err));

  // SSID with quote / control char / empty current values.
  assert(!applySettingsPatch(cur, patchOf("bad\"ssid", nullptr, 0, 0), next, &err));
  RuntimeSettings broken = cur;
  broken.ssid[0] = 0;
  assert(!applySettingsPatch(broken, SettingsPatch{}, next, &err));
  broken.pass[0] = 0;
  assert(!applySettingsPatch(broken, SettingsPatch{}, next, &err));
  // Empty current credentials are fine when the patch supplies both.
  assert(applySettingsPatch(broken, patchOf("x", "abcdefgh", 0, 0), next, &err));
  assert(!strcmp(next.ssid, "x") && !strcmp(next.pass, "abcdefgh"));

  // Range edges.
  assert(applySettingsPatch(cur, patchOf(nullptr, nullptr, 500, 60000), next, &err));
  assert(applySettingsPatch(cur, patchOf(nullptr, nullptr, 60000, 86400000), next, &err));
  assert(!applySettingsPatch(cur, patchOf(nullptr, nullptr, 499, 0), next, &err));
  assert(!applySettingsPatch(cur, patchOf(nullptr, nullptr, 60001, 0), next, &err));
  assert(!applySettingsPatch(cur, patchOf(nullptr, nullptr, 0, 59999), next, &err));
  assert(!applySettingsPatch(cur, patchOf(nullptr, nullptr, 0, 86400001), next, &err));

  // Zero current periods are invalid.
  RuntimeSettings zero = cur;
  zero.pollFastMs = 0;
  assert(!applySettingsPatch(zero, SettingsPatch{}, next, &err));

  // UTF-8 SSID bytes are accepted by validSsid (only control bytes, '"' and '\\' fail).
  assert(applySettingsPatch(cur, patchOf("café", nullptr, 0, 0), next, &err));

  printf("settings apply: ok\n");
}

}  // namespace

int main() {
  test_parse();
  test_apply();
  printf("test_settings: all checks passed\n");
  return 0;
}
