#pragma once

#include "graphics_internal.hpp"

namespace graphics {

class ShadowMap {
public:
	static constexpr VkExtent2D extent = { 2048, 2048 };

	bool initialize();
	void shutdown();
	VkFormat depthFormat() const { return format; }
	VkSampler comparisonSampler() const { return sampler; }
	VkDescriptorImageInfo descriptorInfo() const;

	void begin(VkCommandBuffer command, float constant_bias, float slope_bias) const;
	void end(VkCommandBuffer command);

private:
	VkFormat format = VK_FORMAT_UNDEFINED;
	VkImage image = VK_NULL_HANDLE;
	VmaAllocation allocation = nullptr;
	VkImageView view = VK_NULL_HANDLE;
	VkSampler sampler = VK_NULL_HANDLE;
	bool ready_to_sample = false;
};

}
