///                                                                           
/// Langulus::Module::Physics                                                 
/// Copyright (c) 2017 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "Field.hpp"
#include "Physics.hpp"

using namespace Euclidean;


/// World construction                                                        
///   @param producer window owner                                            
///   @param descriptor window descriptor                                     
Field::Field(World const* producer, Neat const& descriptor)
   : Downcastable {this}
   , Instance     {producer, descriptor} {
   VERBOSE_PHYSICS("Initializing...");
   Couple(descriptor);
   VERBOSE_PHYSICS("Initialized");
}

/// First stage destruction
void Field::Teardown() {
   Instance::Teardown();
}

/// Refresh the world component on environment change                         
void Field::Refresh() {

}

/// Update the window                                                         
void Field::Update(Real) {

}