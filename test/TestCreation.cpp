///                                                                           
/// Langulus::Module::Physics                                                 
/// Copyright (c) 2017 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/CppAPI/Physical.hpp>
#include <Langulus/Testing.hpp>
#include <Langulus/Thing.hpp>
#include <Langulus/Allocator.hpp>
#include <Langulus/Math/Tags.hpp>
#include <Langulus/Numbers/TAngle.hpp>
#include <Langulus/Verbs/Conjunct.hpp>
#include <Langulus/Verbs/Do.hpp>
#include <Langulus/Verbs/Select.hpp>

using namespace Langulus;
using Things::Thing;


template<class T>
void CreationTest(Thing& parent) {
   auto instance = parent.template CreatePart<T>();
   REQUIRE(instance.GetCount() == 1);
   REQUIRE(instance.IsSparse());
   REQUIRE(instance.template CastsTo<T>());
}

template<class T>
void CreationTestToken(Thing& parent, Token token) {
   auto instance = parent.CreatePartToken(token);
   REQUIRE(instance.GetCount() == 1);
   REQUIRE(instance.IsSparse());
   REQUIRE(instance.CastsTo<T>());
}

#if LANGULUS_FEATURE(MANAGED_REFLECTION)
#if LANGULUS_FEATURE(LOGGING)
struct InputScriptLog final : Logger::Interface {
   mutable std::string mText;
   InputScriptLog() { Logger::AttachRedirector(this); }
   ~InputScriptLog() { Logger::DettachRedirector(this); }
   void Write(std::string_view const& text) const noexcept override { mText += text; }
   void Write(Logger::Style) const noexcept override {}
   void NewLine() const noexcept override {}
   void Clear() const noexcept override {}
   auto GetFilename() const noexcept -> std::string_view override { return {}; }
};
#endif

TEST_CASE("Physics registers arithmetic used by input scripts") {
   auto root = Thing::Root<false>("Physics");
   const auto parsed = Flow::Code {"?.x * 0.05"}.Parse(false);
   REQUIRE(parsed);
}

TEST_CASE("Nested verb contexts are integrated before execution") {
   auto root = Thing::Root<false>("Physics");
   REQUIRE(Flow::Code {"1 conjunct*2 2"}.Parse() == Many {1_real, 2_real});
   const Flow::Code deferred {"(1 conjunct^1 2) conjunct*2 3"};
   REQUIRE(deferred.Parse() == deferred.Parse(false));
   const Flow::Code deferredArgument {"1 conjunct*2 (2 conjunct^1 3)"};
   REQUIRE(deferredArgument.Parse() == deferredArgument.Parse(false));
   Verbs::Conjunct inner {2_real};
   inner.In(1_real);
   Verbs::Conjunct outer {3_real};
   outer.In(inner);
   REQUIRE(Flow::ExecuteVerb({}, outer, true));
   REQUIRE(outer.GetOutput() == Many {1_real, 2_real, 3_real});

   Verbs::Select unresolved {MetaTagOf<Tags::X>()};
   unresolved.In(Many::Past());
   Verbs::Conjunct waiting {3_real};
   waiting.In(unresolved);
   REQUIRE_FALSE(Flow::ExecuteVerb({}, waiting, true));
   REQUIRE_FALSE(waiting.IsDone());

   Verbs::Conjunct completed;
   completed.SetOutput(Many {1_real, 2_real});
   completed.Done();
   Verbs::Conjunct fromCompleted {3_real};
   REQUIRE(Flow::ExecuteVerb(Many {completed}, fromCompleted, true));
   REQUIRE(fromCompleted.GetOutput() == Many {1_real, 2_real, 3_real});

   Verbs::Conjunct noOutput;
   noOutput.Done();
   Verbs::Conjunct fromEmpty {3_real};
   REQUIRE_FALSE(Flow::ExecuteVerb(Many {noOutput}, fromEmpty, true));
   Verbs::Conjunct explicitEmpty {3_real};
   explicitEmpty.In(noOutput);
   REQUIRE_FALSE(Flow::ExecuteVerb(Many {1_real}, explicitEmpty, true));
   Many mixedSource;
   mixedSource.Compose(noOutput);
   mixedSource.Compose(1_real);
   Verbs::Conjunct mixedEmpty {3_real};
   mixedEmpty.In(mixedSource);
   REQUIRE_FALSE(Flow::ExecuteVerb({}, mixedEmpty, true));

   Verbs::Conjunct fromPending {3_real};
   REQUIRE_FALSE(Flow::ExecuteVerb(Many {unresolved}, fromPending, true));
   REQUIRE_FALSE(unresolved.IsDone());

   Verbs::Conjunct sparsePending {3_real};
   REQUIRE_FALSE(Flow::ExecuteVerb(Many {&unresolved}, sparsePending, true));
   Verbs::Conjunct nestedOutput;
   nestedOutput.SetOutput(Many {unresolved});
   nestedOutput.Done();
   Verbs::Conjunct fromNestedOutput {3_real};
   REQUIRE_FALSE(Flow::ExecuteVerb(Many {nestedOutput}, fromNestedOutput, true));
}

#if LANGULUS_FEATURE(LOGGING)
TEST_CASE("Optimizing input expressions does not dispatch on verbs") {
   auto root = Thing::Root<false>("Physics");
   InputScriptLog log;
   const auto parsed = Flow::Code {"?.x * 0.05"}.Parse();
   REQUIRE(parsed);
   INFO(log.mText);
   REQUIRE(log.mText.find("No ability to multiply found for Verb") == std::string::npos);
   REQUIRE(parsed == Flow::Code {"?.x * 0.05"}.Parse(false));
}
#endif
#endif

SCENARIO("Physics creation") {
   static MemoryState memoryState;

   GIVEN("Init and shutdown cycles") {
      for (int repeat = 0; repeat != 10; ++repeat) {
         // Create root entity                                          
         auto root = Thing::Root<false>("Physics");
         
         WHEN("The instance is created via abstraction") {
            CreationTest<Things::World>(root);
            CreationTest<Things::Instance>(root);
            CreationTest<Things::Bond>(root);
            CreationTest<Things::Field>(root);
            CreationTest<Things::Particles>(root);

            root.DumpHierarchy();
            REQUIRE(root.GetParts().GetCount() == 5);
         }

      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         WHEN("The instance is created via token") {
            CreationTestToken<Things::World>(root, "Things::World");
            CreationTestToken<Things::Instance>(root, "Things::Instance");
            CreationTestToken<Things::Bond>(root, "Things::Bond");
            CreationTestToken<Things::Field>(root, "Things::Field");
            CreationTestToken<Things::Particles>(root, "Things::Particles");

            root.DumpHierarchy();
            REQUIRE(root.GetParts().GetCount() == 5);
         }
      #endif

      }
      REQUIRE(memoryState.Assert());
      REQUIRE_FALSE(Allocator::CollectGarbage());
   }
}

TEST_CASE("Relative movement follows the view after yaw and pitch") {
   auto root = Thing::Root("Physics");
   REQUIRE(root.CreatePart<Things::World>());
   auto player = root.CreateChild("Player");
   auto part = player->CreatePart<Things::Instance>(Tags::Place {0, 20, 20});
   REQUIRE(part);
   auto& instance = part.As<Things::Instance>();

   const auto relative = MetaTagOf<Tags::Relative>();
   auto look = Verbs::Move {Math::Yaw {0.6_real}, Math::Pitch {0.4_real}}.In(&instance);
   REQUIRE(look.Run());

   const auto view = instance.GetViewTransform().Invert();
   REQUIRE(Math::Abs(view[2][0]) > 0.1_real);
   REQUIRE(Math::Abs(view[2][1]) > 0.1_real);
   const auto step = 4 * Time {16ms}.Seconds();
   const auto check = [&](Math::Vec4 const& direction, Math::Vec3 const& expected) {
      const auto before = instance.GetViewTransform().GetPosition();
      auto move = Verbs::Move {Math::Vec3 {direction} * 4, relative}.In(&instance);
      REQUIRE(move.Run());
      REQUIRE(root.Update(16ms));
      const auto displacement = instance.GetViewTransform().GetPosition() - before;
      const auto local = view * Math::Vec4 {displacement, 0};
      REQUIRE(local[0] == doctest::Approx(expected[0] * step).epsilon(1e-5));
      REQUIRE(local[1] == doctest::Approx(expected[1] * step).epsilon(1e-5));
      REQUIRE(local[2] == doctest::Approx(expected[2] * step).epsilon(1e-5));
   };
   check(Axes::Forward<Real>, {0, 0, -1});
   check(Axes::Backward<Real>, {0, 0, 1});
   check(Axes::Left<Real>, {-1, 0, 0});
   check(Axes::Right<Real>, {1, 0, 0});
}

