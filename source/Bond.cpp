///                                                                           
/// Langulus::Module::Physics                                                 
/// Copyright (c) 2017 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "Bond.hpp"
#include "Physics.hpp"

using namespace Euclidean;


/// Bond construction                                                         
///   @param producer the worlds that ouns the constraint                     
///   @param descriptor constraint descriptor                                 
Bond::Bond(World const* producer, Neat const& descriptor)
   : Downcastable {this}
   , ProducedFrom {producer, descriptor} {
   VERBOSE_PHYSICS("Initializing...");
   Couple(descriptor);
   VERBOSE_PHYSICS("Initialized");
}

/// First stage destruction
void Bond::Teardown() {
   ProducedFrom<World>::Teardown();
   Things::Part::Teardown();
}

/// Refresh the component on environment change                               
void Bond::Refresh() {

}

/// Update the component                                                      
void Bond::Update(Real) {

}