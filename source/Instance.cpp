///                                                                           
/// Langulus::Module::Physics                                                 
/// Copyright (c) 2017 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "Instance.hpp"
#include "Physics.hpp"
#include <Langulus/Things/Hierarchy-Seek.inl>

using namespace Euclidean;


/// Instance construction                                                     
///   @param producer the world that owns the instance                        
///   @param descriptor instance descriptor                                   
Instance::Instance(World const* producer, Neat const& descriptor)
   : Downcastable {this}
   , ProducedFrom {producer, descriptor} {
   VERBOSE_PHYSICS("Initializing...");
   Couple(descriptor);
   SeekValueAux<Tags::Place       >(descriptor, mData.mPosition    );
   SeekValueAux<Tags::Size        >(descriptor, mData.mScale       );
   SeekValueAux<Tags::Aim         >(descriptor, mData.mAim         );
   SeekValueAux<Tags::Level       >(descriptor, mData.mLevel       );
   SeekValueAux<Tags::Acceleration>(descriptor, mData.mAcceleration);
   SeekValueAux<Tags::Bilateral   >(descriptor, mData.mBilateral   );
   SeekValueAux<Tags::Pickable    >(descriptor, mData.mPickable    );
   SeekValueAux<Tags::Solid       >(descriptor, mData.mSolid       );
   SeekValueAux<Tags::Velocity    >(descriptor, mData.mVelocity    );
   SeekValueAux<Tags::Static      >(descriptor, mData.mStatic      );
   if (not SeekValueAux(descriptor, mColor)) {
      // LOCAL (not upstream): the tagged seek only finds color(...), but  
      // scenes pass a plain RGBA (e.g. Colors::Black in Mod-Vulkan's     
      // TestRenderer), so every instance stayed white                    
      bool found = false;
      auto scan = [&](Many const& block) {
         if (not found and block.GetCount() and block.template IsExact<RGBA>()) {
            mColor = block.template As<RGBA>();
            found = true;
         }
      };
      descriptor.ForEachData([&](Many const& bucket) {
         if (bucket.IsDeep())
            bucket.ForEach([&](Many const& inner) { scan(inner); });
         else
            scan(bucket);
         return found ? Loop::Break : Loop::Continue;
      });
   }
   mData.mAim.w = 1;
   VERBOSE_PHYSICS("Initialized");
}

/// Update the instance                                                       
///   @param dt time between updates, in seconds                              
void Instance::Update(Real dt) {
   // Apply one-time impulse                                            
   mData.mImpulse +=
      (mData.mUseImpulse * mData.mUseBoundness) +
      (mData.mSimImpulse * mData.mSimBoundness);
   mData.mUseImpulse = 0;
   mData.mSimImpulse = 0;

   mData.mPosition += mData.mImpulse * dt;
   mData.mImpulse = 0;

   // Change velocity and apply it                                      
   mData.mVelocity +=
      (mData.mUseVelocity * mData.mUseBoundness) +
      (mData.mSimVelocity * mData.mSimBoundness);
   mData.mUseVelocity = 0;
   mData.mSimVelocity = 0;

   mData.mPosition = mData.GetPositionNext(dt);
   mData.mVelocity = mData.GetVelocityNext(dt);

   // Change level                                                      
   mData.mLevel +=
      (mData.mUseLevelChange * Level(dt * mData.mUseBoundness)) +
      (mData.mSimLevelChange * Level(dt * mData.mSimBoundness));
   mData.mSimLevelChange = 0;
   mData.mUseLevelChange = 0;
}

/// First stage destruction                                                   
void Instance::Teardown() {
   mDomain.Reset();
   mData.mParent.Reset();

   ProducedFrom<World>::Teardown();
   Things::Instance::Teardown();
}

/// Refresh the instance's properties on environment change                   
void Instance::Refresh() {
   const auto domain = SeekPart<Things::Mesh>();
   if (*mDomain != domain) {
      mDomain.Reset();
      if (domain) mDomain = domain;
   }
}

/// Move, rotate, resize verb                                                 
///   @param verb the move verb                                               
void Instance::Move(Verb& verb) {
   // LOCAL (not upstream): an absolute move to a point only added an       
   // impulse, applied as position += impulse * dt by World::Update (which  
   // needs a flow, and didn't move anything here). Place the instance at   
   // the point directly, as TInstance::Move documents ("sets a new        
   // position"); relative moves and normals still go through TInstance.   
   bool relative = false;
   verb.ForEachDeep([&relative](RTTI::TMeta const& tag) {
      if (tag == MetaTagOf<Tags::Relative>())
         relative = true;
   });
   if (not relative) {
      bool placed = false;
      verb.ForEachDeep([&](Tag const& tag) {
         if (!tag.IsTag<Tags::Place>()) return;
         LglsAssert(tag.Is<Real>() and (tag.GetCount() == 2 or tag.GetCount() == 3),
                    "move place expects two or three coordinates");
         for (size_t i = 0; i < tag.GetCount(); ++i)
            mData.mPosition[i] = tag.AsAt<Real>(i) * verb.GetMass();
         placed = true;
      });
      if (placed) {
         verb.Done();
         return;
      }
      verb.ForEachDeep([&](Vec3 const& point) {
         mData.mPosition = point * verb.GetMass();
         placed = true;
      });
      if (placed) {
         verb.Done();
         return;
      }
   }
   mData.Move(verb);
}

/// Cull the instance, based on LOD state                                     
///   @param state the lod state to test                                      
///   @return true if instance is culled (doesn't intersect frusta)           
bool Instance::Cull(LOD const& state) const noexcept {
   // Quick octave-based cull                                           
   if (state.mLevel >= mData.mLevel + 1) {
      // We're looking at the instance from a higher octave             
      // Discard - the thing is likely too small to be seen             
      // Small things will be batched as points/volumes and drawn       
      // separately. This is not the place for them                     
      return true;
   }

   if (mData.mScale.IsDegenerate()) {
      // If scale is zero, then instance is never culled                
      //TODO maybe do it opposite and use infinite scale to not cull    
      return false;
   }

   const auto box = mData.GetRangeRotated(state.mLevel);
   return not state.mFrustum.Intersects(box);
}

Level Instance::GetLevel() const noexcept {
   return mData.mLevel;
}

Mat4 Instance::GetModelTransform(LOD const& lod) const noexcept {
   return mData.GetModelTransform(lod.mLevel);
}

Mat4 Instance::GetModelTransform(Level const& level) const noexcept {
   return mData.GetModelTransform(level);
}

Mat4 Instance::GetViewTransform(LOD const& lod) const noexcept {
   return mData.GetViewTransform(lod.mLevel);
}

Mat4 Instance::GetViewTransform(Level const& level) const noexcept {
   return mData.GetViewTransform(level);
}

auto Instance::GetColor() const noexcept -> RGBA {
   return *mColor;
}
