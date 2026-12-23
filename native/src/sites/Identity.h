#pragma once
#include "CampaignId.h"

#include <cstdint>
#include <string>
#include <string_view>

// The identity of a site (Docs/PLAN-STARTER.md 6.1): fixed by the format, the same in every save of a campaign and on every
// load order. No OS call, no engine call.
namespace ls::sites
{
	class IdentityText
	{
	public:
		IdentityText& Name(std::string_view plugin)  // lower case (ASCII) and a zero byte
		{
			for (const char c : plugin) {
				bytes_ += c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c;
			}
			bytes_ += '\0';
			return *this;
		}
		template <class T>
		IdentityText& Value(T value)
		{
			std::uint8_t raw[sizeof(T)];
			save::SetLe(raw, value);
			bytes_.append(reinterpret_cast<const char*>(raw), sizeof(raw));
			return *this;
		}
		std::uint64_t Hash() const { return save::Fnv1a64(reinterpret_cast<const std::uint8_t*>(bytes_.data()), bytes_.size()); }

	private:
		std::string bytes_;
	};

	// The layout is part of it: one spot of a planet can hold another layout after a reload.
	inline std::uint64_t GeneratedIdentity(std::string_view planetPlugin, std::uint32_t planet, std::string_view layoutPlugin, std::uint32_t layout, double longitude, double latitude)
	{
		const auto place = [](double v) { return v == 0 ? 0.0 : v; };  // -0.0 is the same place as 0.0
		return IdentityText().Name(planetPlugin).Value(planet).Name(layoutPlugin).Value(layout).Value(place(longitude)).Value(place(latitude)).Hash();
	}
	// A hand-placed marker: the same in every save.
	inline std::uint64_t FixedIdentity(std::string_view markerPlugin, std::uint32_t marker) { return IdentityText().Name("fixed").Name(markerPlugin).Value(marker).Hash(); }
	// Planet, layout or position is not known.
	inline std::uint64_t WeakIdentity(const save::Campaign& campaign, std::uint32_t instance, std::uint64_t utcMs)
	{
		IdentityText text;
		text.Name("weak");
		for (const std::uint8_t b : campaign) {
			text.Value(b);
		}
		return text.Value(instance).Value(utcMs).Hash();
	}
}
