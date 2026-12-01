#ifndef GAME_PLAYCALLPHASE_H
#define GAME_PLAYCALLPHASE_H

/* The game phase in which both teams huddle and pick their plays, under the
   play-call clock, until both plays are chosen. Mini-games install derived
   objects. */

class PlayCallPhase {
public:
    virtual void InitState();
    virtual void Shutdown();
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit(float dt);
    virtual int GetPlayCallTime();
};

/* .sdata word whose initial value is the object at 0x803EC908, the .sbss word
   in which 0x800CF100 stores this vtable. */
extern PlayCallPhase *gPlayCallPhase;

#endif
