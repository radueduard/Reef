//
// Created by radue on 11/5/2024.
//

#pragma once


#include "components/window.h"

namespace Coral::Reef {
    class Layer {
        template <typename T>
        friend class Container;

        friend class Manager;

    public:
        Layer() = default;
        virtual ~Layer() = default;

        Layer(const Layer&) = delete;
        Layer& operator=(const Layer&) = delete;

    protected:
        virtual void OnGUIAttach() {}
        virtual void OnGUIDetach() {}
        virtual void OnGUIUpdate() {}

        template <typename... Args> requires std::is_constructible_v<Window, Args...>
        void AddWindow(Args&&... args)
        {
            std::unique_ptr<Window> window = std::make_unique<Window>(std::forward<Args>(args)...);
            m_windows.emplace_back(std::move(window));
        }

    private:
        void OnGUIRender() const
        {
            for (const auto& window : m_windows) {
                window->Render();
            }
        }

        std::vector<std::unique_ptr<Window>> m_windows;
    };
}
