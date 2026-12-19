#include "supergradhermetic.h"

namespace esphome::supergradhermetic {

static const char *const TAG = "supergradhermetic.utils";


// Time
t_time
timeDiff(
        t_time time1,
        t_time time2)
{
    t_time deltaTime = time2 - time1;

    return deltaTime;
}


#define MILLIS_WAIT_MAX 5500UL

void
millisWait(
        uint32_t millis)
{
    if (millis > MILLIS_WAIT_MAX)
    {
        delay(MILLIS_WAIT_MAX);
    }
    else
    {
        delay(millis);
    }
}


// Critical Section
AutoCS::AutoCS(portMUX_TYPE *spinlock)
:
        spinlock_(spinlock)
{
    taskENTER_CRITICAL(spinlock_);
}

AutoCS::~AutoCS()
{
    taskEXIT_CRITICAL(spinlock_);
}


}  // namespace esphome::supergradhermetic
