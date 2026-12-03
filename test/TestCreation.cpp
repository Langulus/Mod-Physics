///                                                                           
/// Langulus::Module::Physics                                                 
/// Copyright (c) 2017 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/Scene.hpp>
#include <Langulus/CppAPI/Physical.hpp>
#include <Langulus/Testing.hpp>
#include <Langulus/Thing.hpp>
#include <Langulus/Allocator.hpp>

using namespace Langulus;
using Things::Thing;

TEST_CASE("Absolute Flow placement moves one selected instance and preserves omitted depth") {
   auto root = Thing::Root("Physics");
   root.CreatePart<Things::World>();
   auto sprite = root.CreateChild();
   sprite->SetName("sprite");
   sprite->CreatePart<Things::Instance>();
   const auto* body = dynamic_cast<const Things::Instance*>(sprite->GetPartMeta(MetaDataOf<Things::Instance>()));
   REQUIRE(body);
   Things::ExecuteIn(root, Flow::Code{"(#sprite.Euclidean::Instance) move place(288, 182, 3)"});
   auto p = body->GetModelTransform().GetPosition();
   CHECK(p[0] == 288);
   CHECK(p[1] == 182);
   CHECK(p[2] == 3);
   Things::ExecuteIn(root, Flow::Code{"(#sprite.Euclidean::Instance) move place(624, 466)"});
   p = body->GetModelTransform().GetPosition();
   CHECK(p[0] == 624);
   CHECK(p[1] == 466);
   CHECK(p[2] == 3);
}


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

