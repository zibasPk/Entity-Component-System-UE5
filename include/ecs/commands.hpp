#pragma once
#include <ecs/types.hpp>
#include <ecs/registry.hpp>

#include <utility>


namespace ecs {
    namespace detail {
        /// @brief A deferred change to a Registry. Commands are created and run by CommandBuffer only.
        class ICommand {
            public:
                // disable copy and move
                ICommand(const ICommand&) = delete;
                ICommand& operator=(const ICommand&) = delete;
                ICommand(ICommand&&) = delete;
                ICommand& operator=(ICommand&&) = delete;

                virtual ~ICommand() = default;
                virtual void apply(Registry& registry) = 0;
            protected:
                ICommand() = default;

            };

        class DestroyEntityCommand final : public ICommand {
        public:
            explicit DestroyEntityCommand(Entity entity) noexcept : entity_(entity) {}
            void apply(Registry& registry) override;
        private:
            Entity entity_;
        };

        template <typename T>
        class RemoveComponentCommand final : public ICommand {
        public:
            explicit RemoveComponentCommand(Entity entity) noexcept : entity_(entity) {}
            void apply(Registry& registry) override;
        private:
            Entity entity_;
        };

        template <typename T>
        class AddComponentCommand final : public ICommand {
        public:
            /// @brief Builds the component in place with component_(args...). Parentheses in a member
            /// initializer are direct-initialization, the same as emplace_back uses, so a deferred add
            /// builds exactly what Registry::add_component would. Not noexcept: T's constructor may throw.
            template <typename... Args>
            explicit AddComponentCommand(Entity entity, Args&&... args)
                : entity_(entity), component_(std::forward<Args>(args)...) {}

            void apply(Registry& registry) override;
        private:
            Entity entity_;
            T component_;
        };

        inline void DestroyEntityCommand::apply(Registry &registry)
        {
            registry.destroy_entity(entity_);
        }

        template <typename T>
        inline void RemoveComponentCommand<T>::apply(Registry &registry)
        {
            registry.remove_component<T>(entity_);
        }

        template <typename T>
        inline void AddComponentCommand<T>::apply(Registry &registry)
        {
            registry.add_component<T>(entity_, std::move(component_));
        }
    }
}
