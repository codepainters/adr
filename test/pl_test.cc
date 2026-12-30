#include "gtest/gtest.h"

#include <string>
#include <string_view>
#include <vector>

#include "utl/helpers/algorithm.h"

#include "adr/adr.h"
#include "adr/guess_context.h"
#include "adr/import_context.h"
#include "adr/normalize.h"
#include "adr/score.h"
#include "adr/typeahead.h"

TEST(adr, normalize_polish_l_with_stroke) {
  EXPECT_EQ("palac", adr::normalize("palac"));
  EXPECT_EQ("palac", adr::normalize("pałac"));
  EXPECT_EQ("palac", adr::normalize("PAŁAC"));
  EXPECT_EQ("lodz", adr::normalize("Łódź"));
}

// "ł" has no Unicode decomposition. Without folding, "palac" doesn't find
// "Pałac Prezydencki" but only its Czech translation "Prezidentský Palác".
TEST(adr, guess_polish_l_with_stroke) {
  constexpr auto const kPolish = std::string_view{"Pałac Prezydencki"};
  constexpr auto const kCzech = std::string_view{"Prezidentský Palác"};

  auto t = adr::typeahead{};
  auto ictx = adr::import_context{};
  auto const polish_idx = t.get_or_create_string(ictx, kPolish);
  t.get_or_create_string(ictx, kCzech);
  t.build_ngram_index();

  auto ctx = adr::guess_context{};
  ctx.resize(t);

  for (auto const query : {"palac", "pałac"}) {
    auto const normalized = std::string{adr::normalize(query)};

    t.guess<false>(normalized, ctx);
    EXPECT_TRUE(utl::any_of(ctx.string_matches_, [&](auto const& m) {
      return m.idx_ == polish_idx;
    })) << query;

    auto const score = [&](std::string_view name) {
      return adr::get_match_score(name, normalized, ctx.sift4_offset_arr_,
                                  ctx.normalize_buf_, ctx.phrase_mem_,
                                  ctx.s_tokens_mem_, ctx.q_tokens_mem_);
    };
    EXPECT_LT(score(kPolish), score(kCzech)) << query;
  }
}
