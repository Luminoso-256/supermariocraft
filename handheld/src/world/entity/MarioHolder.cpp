//
// Created by lumen on 3/26/2023.
//
#include "MarioHolder.h"
#include "EntityTypes.h"
MarioHolder::MarioHolder(Level *level) : super(level){

}

int MarioHolder::getEntityTypeId() const {
    return EntityTypes::IdMarioHolder;
}
void MarioHolder::addAdditonalSaveData(CompoundTag *tag) {}
void MarioHolder::readAdditionalSaveData(CompoundTag *tag) {}