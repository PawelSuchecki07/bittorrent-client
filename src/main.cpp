#include <iostream>
#include <string>
#include "bencode.h"

using json = nlohmann::json;

static int passed = 0;
static int failed = 0;

void check(const std::string& name, bool condition) {
    if (condition) {
        std::cout << "[PASS] " << name << "\n";
        ++passed;
    } else {
        std::cerr << "[FAIL] " << name << "\n";
        ++failed;
    }
}

// ── decodeBencodedString ────────────────────────────────────────────────────
void test_string() {
    auto r1 = decodeBencodedString("4:spam", 0);
    check("string: 'spam'",            r1.first == "spam");
    check("string: 'spam' ate 6",      r1.second == 6);

    auto r2 = decodeBencodedString("0:", 0);
    check("string: pusty",             r2.first == "");
    check("string: pusty ate 2",       r2.second == 2);

    auto r3 = decodeBencodedString("1:x", 0);
    check("string: jeden znak",        r3.first == "x");
    check("string: jeden znak ate 3",  r3.second == 3);

    auto r4 = decodeBencodedString("10:abcdefghij", 0);
    check("string: 10 znakow",         r4.first == "abcdefghij");
    check("string: 10 znakow ate 13",  r4.second == 13);

    auto r5 = decodeBencodedString("4:spam1:x", 6);
    check("string: offset pos=6",      r5.first == "x");
    check("string: offset ate 3",      r5.second == 3);

    auto r6 = decodeBencodedString("11:hello world", 0);
    check("string: spacja w srodku",   r6.first == "hello world");
    check("string: spacja ate 14",     r6.second == 14);
}

// ── decodeBencodedInteger ───────────────────────────────────────────────────
void test_integer() {
    auto r1 = decodeBencodedInteger("i42e", 0);
    check("int: 42",                   r1.first == 42);
    check("int: 42 ate 4",            r1.second == 4);

    auto r2 = decodeBencodedInteger("i0e", 0);
    check("int: zero",                 r2.first == 0);
    check("int: zero ate 3",          r2.second == 3);

    auto r3 = decodeBencodedInteger("i1000e", 0);
    check("int: duza liczba",          r3.first == 1000);
    check("int: duza ate 6",          r3.second == 6);

    auto r4 = decodeBencodedInteger("i-42e", 0);
    check("int: ujemna",               r4.first == -42);
    check("int: ujemna ate 5",        r4.second == 5);

    auto r5 = decodeBencodedInteger("i-1e", 0);
    check("int: -1",                   r5.first == -1);

    auto r6 = decodeBencodedInteger("i9999999999e", 0);
    check("int: bardzo duza",          r6.first == 9999999999LL);
}

// ── decodeBencodedList ──────────────────────────────────────────────────────
void test_list() {
    auto r1 = decodeBencodedList("le", 0);
    check("list: pusta",               r1.first == json::array());
    check("list: pusta ate 2",         r1.second == 2);

    auto r2 = decodeBencodedList("li52ei17ee", 0);
    check("list: dwie liczby",         r2.first == json::array({52, 17}));
    check("list: dwie liczby ate 10",  r2.second == 10);

    auto r3 = decodeBencodedList("l4:spam4:eggse", 0);
    check("list: dwa stringi",         r3.first == json::array({"spam", "eggs"}));
    check("list: dwa stringi ate 14",  r3.second == 14);

    auto r4 = decodeBencodedList("l4:spami42ee", 0);
    check("list: string + liczba",     r4.first == json::array({"spam", 42}));
    check("list: string + liczba ate", r4.second == 12);

    // lista w liscie
    auto r5 = decodeBencodedList("ll4:spamee", 0);
    check("list: zagniezdzona lista",  r5.first == json::array({json::array({"spam"})}));
    check("list: zagniezdzona ate 10", r5.second == 10);

    // dwie zagniezdzone listy
    auto r6 = decodeBencodedList("lli1ei2eeli3ei4eee", 0);
    check("list: dwie zagniezdzone",   r6.first == json::array({json::array({1, 2}), json::array({3, 4})}));

    // lista z dictem w srodku  d3:fooi1ee  => {"foo":1}
    auto r7 = decodeBencodedList("ld3:fooi1eee", 0);
    json expected_r7 = json::array();
    expected_r7.push_back(json::object({{"foo", 1}}));
    check("list: dict w liscie",       r7.first == expected_r7);
}

// ── decodeBencodedDict ──────────────────────────────────────────────────────
void test_dict() {
    // prosty slownik: d3:foo3:bare = {"foo":"bar"}
    auto r1 = decodeBencodedDict("d3:foo3:bare", 0);
    check("dict: string->string",      r1.first == json::object({{"foo", "bar"}}));
    check("dict: string->string ate",  r1.second == 12);

    // wartosc jako liczba: d3:bazi42ee = {"baz":42}
    auto r2 = decodeBencodedDict("d3:bazi42ee", 0);
    check("dict: string->int",         r2.first == json::object({{"baz", 42}}));

    // dwa klucze
    auto r3 = decodeBencodedDict("d3:foo3:bar3:bazi42ee", 0);
    json exp3 = json::object({{"foo", "bar"}, {"baz", 42}});
    check("dict: dwa klucze",          r3.first == exp3);

    // wartosc jako lista: d4:listli1ei2eee = {"list":[1,2]}
    auto r4 = decodeBencodedDict("d4:listli1ei2eee", 0);
    json exp4 = json::object({{"list", json::array({1, 2})}});
    check("dict: lista jako wartosc",  r4.first == exp4);

    // dict w diccie: d5:innerd3:fooi1eee = {"inner":{"foo":1}}
    auto r5 = decodeBencodedDict("d5:innerd3:fooi1eee", 0);
    json exp5 = json::object({{"inner", json::object({{"foo", 1}})}});
    check("dict: dict w diccie",       r5.first == exp5);

    // pusty slownik
    auto r6 = decodeBencodedDict("de", 0);
    check("dict: pusty",               r6.first == json::object());
    check("dict: pusty ate 2",         r6.second == 2);
}

// ── decodeBencodedText ──────────────────────────────────────────────────────
void test_text() {
    auto r1 = decodeBencodedText("4:spam");
    check("text: string value",        r1.first == "spam");
    check("text: string ate 6",        r1.second == 6);

    auto r2 = decodeBencodedText("i42e");
    check("text: int value",           r2.first == 42);
    check("text: int ate 4",           r2.second == 4);

    auto r3 = decodeBencodedText("li52ei17ee");
    check("text: lista value",         r3.first == json::array({52, 17}));
    check("text: lista ate 10",        r3.second == 10);

    auto r4 = decodeBencodedText("4:spami99e");
    check("text: tylko pierwszy elem", r4.first == "spam");
    check("text: tylko pierwszy ate",  r4.second == 6);

    auto r5 = decodeBencodedText("i-7e");
    check("text: ujemny int",          r5.first == -7);

    auto r6 = decodeBencodedText("le");
    check("text: pusta lista",         r6.first == json::array());
    check("text: pusta lista ate 2",   r6.second == 2);

    auto r7 = decodeBencodedText("d3:fooi1ee");
    check("text: dict value",          r7.first == json::object({{"foo", 1}}));
}

// ── zlozone struktury ───────────────────────────────────────────────────────
void test_complex() {
    // torrent-like: dict z nazwa, rozmiarem i lista plikow
    // d4:name8:test.txt4:sizei1024e5:filesli1ei2eee
    // = {"name":"test.txt","size":1024,"files":[1,2]}
    auto r1 = decodeBencodedDict("d4:name8:test.txt4:sizei1024e5:filesli1ei2eee", 0);
    json exp1 = json::object({
        {"name", "test.txt"},
        {"size", 1024},
        {"files", json::array({1, 2})}
    });
    check("complex: dict z lista",     r1.first == exp1);

    // lista dictow
    // ld3:fooi1eed3:fooi2eee = [{"foo":1},{"foo":2}]
    auto r2 = decodeBencodedList("ld3:fooi1eed3:fooi2eee", 0);
    json exp2 = json::array({
        json::object({{"foo", 1}}),
        json::object({{"foo", 2}})
    });
    check("complex: lista dictow",     r2.first == exp2);

    // 3 poziomy zagniezdzen: lista list list
    // llli1eeee = [[[1]]]
    auto r3 = decodeBencodedList("llli1eeee", 0);
    json exp3 = json::array({json::array({json::array({1})})});
    check("complex: 3 poziomy list",   r3.first == exp3);
}

// ───────────────────────────────────────────────────────────────────────────
int main() {
    std::cout << "\n=== decodeBencodedString ===\n";
    test_string();

    std::cout << "\n=== decodeBencodedInteger ===\n";
    test_integer();

    std::cout << "\n=== decodeBencodedList ===\n";
    test_list();

    std::cout << "\n=== decodeBencodedDict ===\n";
    test_dict();

    std::cout << "\n=== decodeBencodedText ===\n";
    test_text();

    std::cout << "\n=== zlozone struktury ===\n";
    test_complex();

    std::cout << "\n── Wyniki: " << passed << " passed, " << failed << " failed ──\n";


    std::string final_test_bencoded = "d8:announce39:udp://tracker.example.com:1337/announce7:comment31:test torrent for bencode parser10:created by12:PawelEncoder13:creation datei1718000000e4:infod6:lengthi351203e4:name8:test.txt12:piece lengthi16384e6:pieces40:AAAAAAAAAAAAAAAAAAAABBBBBBBBBBBBBBBBBBBBee";
    auto final_test_decoded = decodeBencodedText(final_test_bencoded);
    std::cout  << final_test_decoded.first;


    return failed == 0 ? 0 : 1;




}
