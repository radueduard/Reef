//
// Created by radue on 2/8/2025.
//

#pragma once
#include <type_traits>

#include "manager.h"
#include "layer.h"

namespace Coral::Reef {
    template <typename T>
    class Container {
    	static_assert(std::is_base_of_v<Layer, T>, "T must be a subclass of Layer");
    public:
        Container() = default;
		Container(nullptr_t) : m_layer(nullptr) {}

    	template <typename... Args> requires std::constructible_from<T, Args...>
        explicit Container(Args&&... args) : m_layer(new T(std::forward<Args>(args)...)) {
            Context::GUIManager().AddLayer(m_layer);
            static_cast<Layer *>(m_layer)->OnGUIAttach();
        }
        ~Container() {
            if (m_layer == nullptr) {
                return;
            }
            static_cast<Layer *>(m_layer)->OnGUIDetach();
            Context::GUIManager().RemoveLayer(static_cast<Layer *>(m_layer));
            delete m_layer;
        }

        Container(const Container&) = delete;
        Container& operator=(const Container&) = delete;

        Container(Container&& other) noexcept {
	        m_layer = other.m_layer;
			other.m_layer = nullptr;
        }
        Container& operator=(Container&& other) noexcept {
			if (this != &other) {
				delete m_layer;
				m_layer = other.m_layer;
				other.m_layer = nullptr;
			}
			return *this;
		}

        T& operator *() const {
            return *m_layer;
        }

        T* operator ->() const {
            return m_layer;
        }

        void reset() {
        	if (m_layer == nullptr) {
        		return;
        	}
        	static_cast<Layer *>(m_layer)->OnGUIDetach();
        	Context::GUIManager().RemoveLayer(m_layer);
        	delete m_layer;
        	m_layer = nullptr;
        }

    	bool operator==(const nullptr_t) const {
			return m_layer == nullptr;
		}

		bool operator!=(const nullptr_t) const {
			return m_layer != nullptr;
		}
    private:
        T* m_layer = nullptr;
    };
}
