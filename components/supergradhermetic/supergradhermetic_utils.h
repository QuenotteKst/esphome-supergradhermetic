#pragma once

// Namespace forward declaration
#define NS_FWD_DECL(_NS, _FWD_DECL) namespace _NS { _FWD_DECL; };

namespace esphome::supergradhermetic {

template <typename Enum>
constexpr typename std::enable_if<std::is_enum<Enum>::value, typename std::underlying_type<Enum>::type>::type
get_underlying(
        Enum const& value)
{
    return static_cast<typename std::underlying_type<Enum>::type>(value);
}

// Time
t_time
timeDiff(
        t_time time1,
        t_time time2);

void
millisWait(
        uint32_t millis);


// Critical Section
class AutoCS
{
public:
    AutoCS(portMUX_TYPE *spinlock);

    ~AutoCS();

private:
    portMUX_TYPE* spinlock_;
};

}  // namespace esphome::supergradhermetic
