#pragma once


namespace ecs{
    class Registry;

    class ISystem {
    public:
        // disables copy and move
        ISystem(const ISystem&) = delete;
        ISystem& operator=(const ISystem&) = delete;
        ISystem(ISystem&&) = delete;
        ISystem& operator=(ISystem&&) = delete;

        virtual ~ISystem() = default;
        virtual void update(Registry& registry, float delta_seconds) = 0;
    protected:
        ISystem() = default;
    };
}
