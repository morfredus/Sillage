// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <nlohmann/json.hpp>
#include <string>

#include "check.h"
#include "fixture.h"
#include "sillage/engine.h"

using nlohmann::json;
using sillage::Engine;

static json run(Engine& e, const std::string& request) { return json::parse(e.call(request)); }

static json load(Engine& e) {
    json req = {{"v", 1}, {"id", "1"}, {"op", "load"}, {"dataset", json::parse(kApiFixture)}};
    return run(e, req.dump());
}

static std::string errorCode(const json& r) { return r["ok"].get<bool>() ? "" : r["error"]["code"].get<std::string>(); }

int main() {
    Engine e;

    // Without a dataset only describe and load answer; the rest says so.
    CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"histogram","dim":"lens"})")), std::string("no_dataset"));
    const json d0 = run(e, R"({"v":1,"id":7,"op":"describe"})");
    CHECK(d0["ok"].get<bool>());
    CHECK_EQ(d0["id"].get<int>(), 7);  // the id comes back as it was sent
    CHECK(!d0["result"]["loaded"].get<bool>());

    // Loading.
    const json l = load(e);
    CHECK(l["ok"].get<bool>());
    CHECK_EQ(l["result"]["rows"].get<int>(), 6);
    CHECK_EQ(l["id"].get<std::string>(), std::string("1"));
    CHECK_EQ(run(e, R"({"op":"describe"})")["result"]["rows"].get<int>(), 6);  // no "v": the current version

    // Errors never throw and always carry a code.
    CHECK_EQ(errorCode(run(e, "{not json")), std::string("bad_json"));
    CHECK_EQ(errorCode(run(e, "[1]")), std::string("bad_request"));
    CHECK_EQ(errorCode(run(e, R"({"v":2,"op":"describe"})")), std::string("unsupported_version"));
    CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"dance"})")), std::string("unknown_op"));
    CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"histogram"})")), std::string("bad_request"));
    CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"histogram","dim":"nope"})")), std::string("bad_request"));
    // A misspelled filter must not silently select every photo.
    CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"histogram","dim":"lens","query":{"filters":{"camra":["Cam A"]}}})")), std::string("bad_request"));
    CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"matrix","rows":"keyword","cols":"year"})")), std::string("bad_request"));
    CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"load","dataset":{"count":2}})")), std::string("bad_dataset"));
    CHECK_EQ(run(e, R"({"op":"describe"})")["result"]["rows"].get<int>(), 6);  // the failed load kept the dataset

    // Histogram of a category, through JSON and through the typed call: same numbers.
    const json h = run(e, R"({"v":1,"op":"histogram","dim":"camera","query":{"filters":{"year":{"from":2021}}}})");
    CHECK(h["ok"].get<bool>());
    sillage::Filter f;
    f.yearFrom = 2021;
    const sillage::Counts typed = e.count(f, sillage::Dim::Camera);
    // The years of the catalog, oldest first: the program lists them, it does not work them out.
    const std::vector<int> years = e.years();
    CHECK(!years.empty() && years.front() <= years.back());
    for (std::size_t i = 1; i < years.size(); ++i) CHECK(years[i - 1] < years[i]);
    CHECK_EQ(sillage::Engine().years().size(), std::size_t(0));   // nothing loaded: nothing to list
    CHECK_EQ(h["result"]["total"].get<std::size_t>(), typed.total);
    CHECK_EQ(h["result"]["known"].get<std::size_t>(), typed.known);
    CHECK_EQ(h["result"]["rows"].size(), typed.rows.size());
    CHECK_EQ(h["result"]["rows"][0]["key"].get<std::string>(), typed.rows[0].label);
    CHECK_EQ(h["result"]["rows"][0]["count"].get<std::size_t>(), typed.rows[0].count);

    // Numeric histogram with a filter written as a list of labels and one as ranges.
    const json hf = run(e, R"({"v":1,"op":"histogram","dim":"focal_length","query":{"filters":{"camera":["Cam A"],"iso":[{"min":0,"max":500}]}}})");
    CHECK(hf["ok"].get<bool>());
    CHECK_EQ(hf["result"]["total"].get<int>(), 2);  // rows 0 and 1: Cam A with iso up to 500
    CHECK(!hf["result"]["rows"][0].contains("label"));  // the text of a row is under "key"
    CHECK_EQ(hf["result"]["rows"][0]["key"].get<std::string>(), std::string("35-39 mm"));
    CHECK(hf["result"]["rows"][0].contains("min"));

    // Matrix: cells carry their denominators; a missing value is null, not 0.
    const json m = run(e, R"({"v":1,"op":"matrix","rows":"camera","cols":"year","measure":"median_iso"})");
    CHECK(m["ok"].get<bool>());
    CHECK_EQ(m["result"]["rows"].size(), 2u);
    CHECK_EQ(m["result"]["cols"].size(), 3u);
    CHECK_EQ(m["result"]["unclassified"].get<int>(), 2);  // the undated photo and the one without camera
    CHECK(m["result"]["cells"][0][0]["value"].is_number());

    // The host's own buckets on a numeric axis: two buckets, the labels it gave, in the order it gave.
    const json mr = run(e, R"({"v":1,"op":"matrix","rows":"iso","rows_ranges":[{"min":0,"max":199,"label":"low"},{"min":200,"max":1e9,"label":"high"}],"cols":"year"})");
    CHECK(mr["ok"].get<bool>());
    CHECK_EQ(mr["result"]["rows"].size(), 2u);
    CHECK_EQ(mr["result"]["rows"][0].get<std::string>(), std::string("low"));
    CHECK_EQ(mr["result"]["rows"][1].get<std::string>(), std::string("high"));
    CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"matrix","rows":"iso","rows_ranges":"x","cols":"year"})")), std::string("bad_request"));

    // Places, drift and timeline, on the fixture and on a small dataset with positions.
    {
        const json t = run(e, R"({"v":1,"op":"timeline"})");
        CHECK(t["ok"].get<bool>());
        CHECK_EQ(t["result"]["first_year"].get<int>(), 2020);
        CHECK_EQ(t["result"]["last_year"].get<int>(), 2022);
        CHECK_EQ(t["result"]["cameras"][0]["camera"].get<std::string>(), std::string("Cam A"));   // the most used first
        CHECK_EQ(t["result"]["cameras"][0]["first"].get<std::string>(), std::string("2020-05"));
        CHECK_EQ(t["result"]["cameras"][0]["last"].get<std::string>(), std::string("2022-03"));
        const json dr = run(e, R"({"v":1,"op":"drift"})");
        CHECK(dr["ok"].get<bool>());
        CHECK_EQ(dr["result"]["years"].size(), 3u);   // the undated photo is in no year
        CHECK_EQ(dr["result"]["years"][0]["year"].get<int>(), 2020);
        CHECK_EQ(dr["result"]["years"][0]["average_rating"]["value"].get<double>(), 4.0);
        CHECK_EQ(dr["result"]["keywords"][0]["keyword"].get<std::string>(), std::string("dog"));
        CHECK_EQ(dr["result"]["keywords"][0]["per_year"].size(), 3u);
        CHECK_EQ(dr["result"]["keywords"][0]["per_year"][0].get<int>(), 2);   // both 2020 photos carry it

        Engine g;
        const char* geo = R"({"v":1,"op":"load","dataset":{"count":4,"dictionaries":{},"columns":{
            "taken_at":["2020-01-01 10:00:00","2020-01-02 10:00:00","2020-01-03 10:00:00","2020-01-04 10:00:00"],
            "latitude":[48.85,48.86,-33.9,null],"longitude":[2.35,2.36,151.2,null]}}})";
        CHECK(run(g, geo)["ok"].get<bool>());
        const json pl = run(g, R"({"v":1,"op":"places","step":1})");
        CHECK(pl["ok"].get<bool>());
        CHECK_EQ(pl["result"]["total"].get<int>(), 4);
        CHECK_EQ(pl["result"]["located"].get<int>(), 3);   // the last photo has no position
        CHECK_EQ(pl["result"]["cells"].size(), 2u);
        CHECK_EQ(pl["result"]["cells"][0]["photos"].get<int>(), 2);       // Paris, the two photos in one 1 degree cell
        CHECK_EQ(pl["result"]["cells"][0]["lat_index"].get<int>(), 48);
        CHECK_EQ(pl["result"]["cells"][0]["lon_index"].get<int>(), 2);
        CHECK_EQ(pl["result"]["cells"][1]["lat_index"].get<int>(), -34);  // floor, not truncation: the south-west corner
        CHECK_EQ(errorCode(run(g, R"({"v":1,"op":"places","step":0})")), std::string("bad_request"));
        // A place is also a filter: the squares of the grid, by the index of their south-west corner.
        const json fp = run(g, R"({"v":1,"op":"count","query":{"filters":{"place":{"step":1,"cells":[[48,2]]}}}})");
        CHECK(fp["ok"].get<bool>());
        CHECK_EQ(fp["result"]["total"].get<int>(), 2);
        CHECK_EQ(run(g, R"({"v":1,"op":"count","query":{"filters":{"place":{"step":1,"cells":[[-34,151]]}}}})")["result"]["total"].get<int>(), 1);
        CHECK_EQ(errorCode(run(g, R"({"v":1,"op":"count","query":{"filters":{"place":{"cells":[[1.5,2]]}}}})")), std::string("bad_request"));
        // ... and a filter on a place leaves out the photos without a position
        CHECK_EQ(run(g, R"({"v":1,"op":"count","query":{"filters":{"place":{"step":90,"cells":[[0,0],[-1,1]]}}}})")["result"]["total"].get<int>(), 3);
    }
    {
        const json ov = run(e, R"({"v":1,"op":"overview"})");
        CHECK(ov["ok"].get<bool>());
        CHECK_EQ(ov["result"]["photos"].get<int>(), 6);
        CHECK_EQ(ov["result"]["first"].get<std::string>(), std::string("2020-05-01"));
        CHECK_EQ(ov["result"]["last"].get<std::string>(), std::string("2022-03-03"));
        CHECK_EQ(ov["result"]["cameras"].get<int>(), 2);
        CHECK_EQ(ov["result"]["focal_lengths"].get<int>(), 4);   // 35, 50, 24, 85
        CHECK_EQ(ov["result"]["exif_usable"].get<int>(), 5);     // the photo without a camera is not usable
        CHECK_EQ(ov["result"]["with_library"].get<int>(), 0);   // the fixture has no version column
        const json bk = run(e, R"({"v":1,"op":"breakdown","dim":"year","limit":2})");
        CHECK(bk["ok"].get<bool>());
        CHECK_EQ(bk["result"]["total"].get<int>(), 3);   // three years in the fixture
        CHECK_EQ(bk["result"]["rows"].size(), 2u);        // limited, the most frequent first
        CHECK_EQ(bk["result"]["rows"][0]["key"].get<std::string>(), std::string("2020"));
        CHECK_EQ(bk["result"]["rows"][0]["photos"].get<int>(), 2);
        CHECK_EQ(bk["result"]["rows"][0]["average_rating"]["value"].get<double>(), 4.0);
        CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"breakdown","dim":"nope"})")), std::string("bad_request"));
        const json tf = run(e, R"({"v":1,"op":"top_focals","limit":2})");
        CHECK_EQ(tf["result"]["rows"].size(), 2u);
        CHECK_EQ(tf["result"]["rows"][0]["key"].get<std::string>(), std::string("35 mm"));
        CHECK_EQ(tf["result"]["rows"][0]["count"].get<int>(), 2);
        CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"top_focals","limit":0})")), std::string("bad_request"));
    }

    // Summary and comparison.
    const json s = run(e, R"({"v":1,"op":"summary"})");
    CHECK_EQ(s["result"]["photos"].get<int>(), 6);
    CHECK_EQ(s["result"]["rejected_rate"]["known"].get<int>(), 5);
    const json c = run(e, R"({"v":1,"op":"compare","query_a":{"filters":{"year":{"to":2020}}},"query_b":{"filters":{"year":{"from":2021}}}})");
    CHECK_EQ(c["result"]["a"]["photos"].get<int>(), 2);
    CHECK_EQ(c["result"]["b"]["photos"].get<int>(), 3);

    // Quality: three states per field, and complete / empty photos per group.
    const json q = run(e, R"({"v":1,"op":"quality"})");
    CHECK_EQ(q["result"]["photos"].get<int>(), 6);
    CHECK_EQ(q["result"]["fields"][0]["field"].get<std::string>(), std::string("taken_at"));
    CHECK_EQ(q["result"]["fields"][0]["known"].get<int>(), 5);
    CHECK_EQ(q["result"]["fields"][0]["absent"].get<int>(), 1);
    CHECK_EQ(q["result"]["fields"][0]["unusable"].get<int>(), 0);
    CHECK(q["result"]["fields"][0]["known_rate"].get<double>() > 0.83 && q["result"]["fields"][0]["known_rate"].get<double>() < 0.84);   // 5 of 6
    CHECK_EQ(q["result"]["groups"][0]["group"].get<std::string>(), std::string("shooting"));
    CHECK_EQ(q["result"]["groups"][0]["complete"].get<int>(), 0);  // the fixture has no aperture or shutter speed
    CHECK_EQ(q["result"]["groups"][2]["empty"].get<int>(), 1);     // one photo no sidecar speaks about
    CHECK_EQ(run(e, R"({"v":1,"op":"quality","query":{"filters":{"year":{"from":2021}}}})")["result"]["photos"].get<int>(), 3);

    // Profile: the same selection as every other operation, numbers with their denominators, rhythm in calendar order.
    const json pr = run(e, R"({"v":1,"op":"profile"})");
    CHECK(pr["ok"].get<bool>());
    CHECK_EQ(pr["result"]["photos"].get<int>(), 6);
    CHECK_EQ(pr["result"]["by_month"]["rows"].size(), std::size_t(12));
    CHECK_EQ(pr["result"]["by_weekday"]["rows"][0]["key"].get<std::string>(), std::string("mon"));
    CHECK(pr["result"]["cameras"].is_array());
    CHECK(pr["result"]["observations"].is_array() && pr["result"]["observations"].empty());  // six photos: too few to say anything
    CHECK(pr["result"]["contexts"]["rows"].is_array() && pr["result"]["subjects"]["rows"].is_array());
    CHECK(pr["result"]["median_exposure_compensation"]["value"].is_null());  // nobody gave it: null, never 0
    CHECK_EQ(run(e, R"({"v":1,"op":"profile","query":{"filters":{"year":{"from":2021}}}})")["result"]["photos"].get<int>(), 3);
    // What moved between two periods: the same selection rules, an empty list when there is too little to say.
    const json pc = run(e, R"({"v":1,"op":"profile_changes","query_a":{"filters":{"year":{"to":2020}}},"query_b":{"filters":{"year":{"from":2021}}}})");
    CHECK(pc["ok"].get<bool>() && pc["result"]["changes"].is_array() && pc["result"]["changes"].empty());
    CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"profile_changes","query_a":{"filters":{"year":{"to":"x"}}}})")), std::string("bad_request"));

    // One profile per context: the whole selection, the three cases of a context, and one entry per context.
    const json pbc = run(e, R"({"v":1,"op":"profile_by_context"})");
    CHECK(pbc["ok"].get<bool>());
    const json& pbcr = pbc["result"];
    CHECK_EQ(pbcr["all"]["photos"].get<int>(), 6);
    CHECK_EQ(pbcr["with_context"].get<int>() + pbcr["without_context"].get<int>() + pbcr["unreadable_context"].get<int>(), 6);
    CHECK(pbcr["ambiguous"].is_number() && pbcr["contexts"].is_array());
    for (const json& entry : pbcr["contexts"]) CHECK(entry["context"].is_string() && entry["profile"]["shots"].is_number() && entry["against_rest"].is_array());
    CHECK_EQ(run(e, R"({"v":1,"op":"profile_by_context","query":{"filters":{"year":{"from":2021}}}})")["result"]["all"]["photos"].get<int>(), 3);

    // Count: how many photos, and how many have each piece of information.
    const json n = run(e, R"({"v":1,"op":"count"})");
    CHECK_EQ(n["result"]["total"].get<int>(), 6);
    CHECK_EQ(n["result"]["known"]["camera"].get<int>(), 5);
    CHECK_EQ(n["result"]["known"]["year"].get<int>(), 5);

    // A filter kept as JSON (the "my cameras" of a person) comes back the same, and selects the same photos.
    {
        sillage::Filter kept;
        kept.categories[sillage::Dim::Camera] = {"A", "B"};
        kept.categories[sillage::Dim::Picked] = {"true"};
        kept.ranges[sillage::NumDim::FocalLength] = {{30, 60, "normal"}};
        kept.yearFrom = 2020;
        kept.yearTo = 2022;
        kept.ownedCameras = {"A"};
        kept.dropUnknownCamera = true;
        const std::string text = sillage::filterToJson(kept);
        sillage::Filter back;
        std::string why;
        CHECK(sillage::filterFromJson(text, back, &why) && why.empty());
        CHECK_EQ(sillage::filterToJson(back), text);
        CHECK(sillage::select(*e.dataset(), back) == sillage::select(*e.dataset(), kept));
        CHECK_EQ(sillage::filterToJson(sillage::Filter{}), std::string("{}"));
        sillage::Filter untouched;
        untouched.yearFrom = 1999;
        CHECK(!sillage::filterFromJson("{\"filters\":{\"no_such\":[]}}", untouched, &why) && !why.empty());
        CHECK(!sillage::filterFromJson("not json", untouched, &why));
        CHECK(untouched.yearFrom && *untouched.yearFrom == 1999);   // a refused text leaves the filter as it was
    }

    // Keyword rules: given as data, kept by the engine, read by every calculation, through JSON and through C++.
    {
        const std::string rulesJson = R"({"version":1,"priority":"keywords","rules":[
            {"context":"Dogs","keywords":["Dog"]},{"context":"Outings","keywords":["PARK","walk"]}]})";
        const json set = run(e, std::string(R"({"v":1,"op":"set_context_rules","rules":)") + rulesJson + "}");
        CHECK(set["ok"].get<bool>());
        CHECK_EQ(set["result"]["rules"].get<int>(), 2);
        const json ctx = run(e, R"({"v":1,"op":"histogram","dim":"context"})");   // the first rule wins: photo 0 has dog and park
        CHECK_EQ(ctx["result"]["known"].get<int>(), 4);
        CHECK_EQ(ctx["result"]["rows"][0]["key"].get<std::string>(), std::string("Dogs"));
        CHECK_EQ(ctx["result"]["rows"][0]["count"].get<int>(), 3);
        CHECK_EQ(ctx["result"]["rows"][1]["key"].get<std::string>(), std::string("Outings"));
        const json filtered = run(e, R"({"v":1,"op":"histogram","dim":"camera","query":{"filters":{"context":["Outings"]}}})");
        CHECK_EQ(filtered["result"]["known"].get<int>(), 0);                        // its only photo has no camera
        // The same rules read back, and the keywords with the context each one gives.
        CHECK_EQ(run(e, R"({"v":1,"op":"context_rules"})")["result"]["rules"].size(), std::size_t(2));
        const json use = run(e, R"({"v":1,"op":"keyword_usage"})");
        CHECK_EQ(use["result"]["rows"][0]["keyword"].get<std::string>(), std::string("dog"));
        CHECK_EQ(use["result"]["rows"][0]["photos"].get<int>(), 3);
        CHECK_EQ(use["result"]["rows"][0]["context"].get<std::string>(), std::string("Dogs"));
        CHECK_EQ(use["result"]["rows"][1]["context"].get<std::string>(), std::string("Outings"));
        // The quality report says how many photos with keywords no rule lists: none here, then one when "park" is dropped.
        const json q1 = run(e, R"({"v":1,"op":"quality"})");
        CHECK(q1["result"]["keyword_rules"]["active"].get<bool>());
        CHECK_EQ(q1["result"]["keyword_rules"]["with_keywords"].get<int>(), 4);
        CHECK_EQ(q1["result"]["keyword_rules"]["unassociated"].get<int>(), 0);
        CHECK_EQ(q1["result"]["keyword_rules"]["ambiguous"].get<int>(), 1);      // photo 0 has "dog" and "park", two rules
        CHECK(run(e, R"({"v":1,"op":"set_context_rules","rules":{"rules":[{"context":"Dogs","keywords":["dog"]}]}})")["ok"].get<bool>());
        CHECK_EQ(run(e, R"({"v":1,"op":"quality"})")["result"]["keyword_rules"]["unassociated"].get<int>(), 1);
        // Rules set before a load apply to it, and a load keeps them.
        CHECK(load(e)["ok"].get<bool>());
        CHECK_EQ(run(e, R"({"v":1,"op":"histogram","dim":"context"})")["result"]["known"].get<int>(), 3);
        // Wrong rules are refused with a code and change nothing.
        CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"set_context_rules"})")), std::string("bad_request"));
        CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"set_context_rules","rules":{"rules":[{"keywords":["a"]}]}})")), std::string("bad_request"));
        CHECK_EQ(errorCode(run(e, R"({"v":1,"op":"set_context_rules","rules":{"priority":"both"}})")), std::string("bad_request"));
        CHECK_EQ(run(e, R"({"v":1,"op":"context_rules"})")["result"]["rules"].size(), std::size_t(1));
        // The fromText form and the text a program keeps in its configuration agree.
        sillage::ContextRules fromText;
        std::string why;
        CHECK(sillage::contextRulesFromJson(rulesJson, fromText, &why) && why.empty());
        CHECK(fromText.keywordsFirst && fromText.rules.size() == 2 && fromText.rules[1].keywords.size() == 2);
        sillage::ContextRules again;
        CHECK(sillage::contextRulesFromJson(sillage::contextRulesToJson(fromText), again));
        CHECK_EQ(sillage::contextRulesToJson(again), sillage::contextRulesToJson(fromText));
        CHECK(!sillage::contextRulesFromJson("{\"priority\":\"x\"}", fromText, &why) && !why.empty());
        CHECK(fromText.rules.size() == 2);                       // a refused text leaves the rules as they were
        e.setContextRules({});                                // no rule: the folder contexts again, none in this dataset
        CHECK_EQ(run(e, R"({"v":1,"op":"histogram","dim":"context"})")["result"]["known"].get<int>(), 0);
        CHECK(!run(e, R"({"v":1,"op":"quality"})")["result"]["keyword_rules"]["active"].get<bool>());
    }
    return TEST_RESULT();
}
