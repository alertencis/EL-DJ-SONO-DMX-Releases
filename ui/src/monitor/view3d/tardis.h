/*
  Q Light Controller Plus
  tardis.h

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt
*/

#ifndef TARDIS_H
#define TARDIS_H

#include <QVariant>

/** QLC+ 4 has no undo history: this replaces the one the QLC+ 5 scene expects */
class Tardis final
{
public:
    enum ActionCodes
    {
        FixtureSetPosition,
        GenericItemSetPosition,
        GenericItemSetRotation,
        GenericItemSetScale
    };

    static Tardis *instance() { static Tardis tardis; return &tardis; }
    void enqueueAction(int, quint32, QVariant, QVariant) { }
};

#endif
