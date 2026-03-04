//
// Created by lumen on 3/26/2023.
//

#ifndef MINECRAFTCPP_MARIOHOLDER_H
#define MINECRAFTCPP_MARIOHOLDER_H
#include "Entity.h"
class MarioHolder : public Entity{
    typedef Entity super;
public:
    MarioHolder(Level* level);
    int getEntityTypeId() const;
    void addAdditonalSaveData(CompoundTag* tag);
    void readAdditionalSaveData(CompoundTag* tag);
};
#endif //MINECRAFTCPP_MARIOHOLDER_H
