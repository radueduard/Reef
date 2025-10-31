//
// Created by radue on 2/18/2025.
//

#pragma once

#include <utility>
#include <vector>

#include "element.h"
#include "imgui.h"
#include "gui/manager.h"

namespace Coral::Reef {
	class Text final : public Element {
	public:
		enum class Overflow {
			Clip,
			Fade,
			Ellipsis,
		};

		enum class VerticalAlignment
		{
			Top,
			Middle,
			Bottom,
		};

		enum class HorizontalAlignment
		{
			Left,
			Center,
			Right,
		};

		struct Style {
			Color color = Colors::white;
			f32 fontSize = 13.f;
			FontType fontStyle = FontType::Regular;
			String fontFamily = "Roboto";
			Overflow overflow = Overflow::Clip;
			u32 maxLines = 1;
			Axis direction = Axis::Horizontal;
			VerticalAlignment verticalAlignment = VerticalAlignment::Top;
			HorizontalAlignment horizontalAlignment = HorizontalAlignment::Left;
		};

		explicit Text(String text, const Text::Style& textStyle = {}, const Reef::Style& elementStyle = {
			.backgroundColor = Colors::transparent,
		}) : Element(elementStyle, {}), m_text(std::move(text)), m_textStyle(std::move(textStyle)) {}

		~Text() override = default;

		bool Render() override {
			const bool shouldReset = Element::Render();

			Math::Vector2f position;
			if (m_textStyle.horizontalAlignment == HorizontalAlignment::Left) {
				position.x = m_position.x;
			} else if (m_textStyle.horizontalAlignment == HorizontalAlignment::Center) {
				position.x = m_position.x - (m_textSize.x / 2.f) + (m_currentSize.width / 2.f);
			} else {
				position.x = m_position.x - m_textSize.x + m_currentSize.width;
			}

			if (m_textStyle.verticalAlignment == VerticalAlignment::Top) {
				position.y = m_position.y;
			} else if (m_textStyle.verticalAlignment == VerticalAlignment::Middle) {
				position.y = m_position.y - (m_textSize.y / 2.f) + (m_currentSize.height / 2.f);
			} else {
				position.y = m_position.y - m_textSize.y + m_currentSize.height;
			}

			const ImFont* font = Context::GUIManager().GetFont(m_textStyle.fontStyle, m_textStyle.fontSize);
			ImGui::GetWindowDrawList()->AddText(
				font,
				m_textStyle.fontSize,
				{ position.x, position.y },
				ImGui::ColorConvertFloat4ToU32(static_cast<ImVec4>(m_textStyle.color)),
				m_text.c_str(),
				nullptr,
				m_currentSize.width);

			return shouldReset;
		}

		bool RecreateRequired() override {
			const auto newSize = CalcSize();
			if (newSize == m_textSize) {
				return false;
			}
			m_textSize = newSize;
			m_minSize = m_textSize;
			return true;
		}
	private:
		Math::Vector2<f32> CalcSize() const {
			const auto* font = Context::GUIManager().GetFont(m_textStyle.fontStyle, m_textStyle.fontSize);
			const auto size = font->CalcTextSizeA(
				m_textStyle.fontSize,
				FLT_MAX,
				m_currentSize.width - 1.5f,
				m_text.c_str(),
				nullptr);
			return { size.x, size.y };
		}

		String m_text;
		Text::Style m_textStyle;
		Math::Vector2f m_textSize;
	};
}
