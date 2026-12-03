#include "shadow_map.hpp"

#include <iostream>

namespace graphics {

namespace {

constexpr VkImageSubresourceRange depth_range = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 };
constexpr VkImageUsageFlags depth_usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
constexpr VkPipelineStageFlags depth_stages =
	VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
constexpr VkImageLayout write_layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
constexpr VkImageLayout read_layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

VkFormat selectFormat(VkPhysicalDevice device) {
	const VkFormat candidates[] = { VK_FORMAT_D32_SFLOAT, VK_FORMAT_D16_UNORM };
	constexpr VkFormatFeatureFlags2 required = VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT |
		VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT;
	for (VkFormat candidate : candidates) {
		VkFormatProperties3 features = { .sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3 };
		VkFormatProperties2 properties = { .sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, .pNext = &features };
		vkGetPhysicalDeviceFormatProperties2(device, candidate, &properties);
		if ((features.optimalTilingFeatures & required) != required) continue;

		VkImageFormatProperties image_properties{};
		if (vkGetPhysicalDeviceImageFormatProperties(device, candidate, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL,
		                                            depth_usage, 0, &image_properties) == VK_SUCCESS &&
		    image_properties.maxExtent.width >= ShadowMap::extent.width &&
		    image_properties.maxExtent.height >= ShadowMap::extent.height) {
			return candidate;
		}
	}
	return VK_FORMAT_UNDEFINED;
}

void transition(VkCommandBuffer command, VkImage image, VkImageLayout from, VkImageLayout to,
                VkPipelineStageFlags source_stage, VkPipelineStageFlags destination_stage,
                VkAccessFlags source_access, VkAccessFlags destination_access) {
	const VkImageMemoryBarrier barrier = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
		.srcAccessMask = source_access,
		.dstAccessMask = destination_access,
		.oldLayout = from,
		.newLayout = to,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = image,
		.subresourceRange = depth_range,
	};
	vkCmdPipelineBarrier(command, source_stage, destination_stage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

}

bool ShadowMap::initialize() {
	const auto& context = internal::context;
	format = selectFormat(context.physical_device);
	if (format == VK_FORMAT_UNDEFINED) {
		std::cerr << "No supported depth format for the shadow map\n";
		return false;
	}
	const VkImageCreateInfo image_info = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.imageType = VK_IMAGE_TYPE_2D,
		.format = format,
		.extent = { extent.width, extent.height, 1 },
		.mipLevels = 1,
		.arrayLayers = 1,
		.samples = VK_SAMPLE_COUNT_1_BIT,
		.tiling = VK_IMAGE_TILING_OPTIMAL,
		.usage = depth_usage,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
	};
	const VmaAllocationCreateInfo memory_info = { .usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE };
	if (vmaCreateImage(context.allocator, &image_info, &memory_info, &image, &allocation, nullptr) != VK_SUCCESS) {
		std::cerr << "Failed to allocate the shadow map\n";
		return false;
	}
	const VkImageViewCreateInfo view_info = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = image,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = format,
		.subresourceRange = depth_range,
	};
	if (vkCreateImageView(context.device, &view_info, nullptr, &view) != VK_SUCCESS) {
		std::cerr << "Failed to create the shadow map image view\n";
		return false;
	}
	const VkSamplerCreateInfo sampler_info = {
		.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
		.magFilter = VK_FILTER_NEAREST,
		.minFilter = VK_FILTER_NEAREST,
		.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
		.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
		.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
		.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
		.compareEnable = VK_TRUE,
		.compareOp = VK_COMPARE_OP_LESS,
		.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE,
	};
	if (vkCreateSampler(context.device, &sampler_info, nullptr, &sampler) != VK_SUCCESS) {
		std::cerr << "Failed to create the shadow comparison sampler\n";
		return false;
	}
	return true;
}

void ShadowMap::shutdown() {
	const auto& context = internal::context;
	vkDestroySampler(context.device, sampler, nullptr);
	vkDestroyImageView(context.device, view, nullptr);
	vmaDestroyImage(context.allocator, image, allocation);
	*this = {};
}

VkDescriptorImageInfo ShadowMap::descriptorInfo() const {
	return { .imageView = view, .imageLayout = read_layout };
}

void ShadowMap::begin(VkCommandBuffer command, float constant_bias, float slope_bias) const {
	transition(command, image, ready_to_sample ? read_layout : VK_IMAGE_LAYOUT_UNDEFINED, write_layout,
	           ready_to_sample ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
	           depth_stages, ready_to_sample ? VK_ACCESS_SHADER_READ_BIT : 0,
	           VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);

	const VkRenderingAttachmentInfo depth_attachment = {
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = view,
		.imageLayout = write_layout,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
		.clearValue = { .depthStencil = { 1.0f, 0 } },
	};
	const VkRenderingInfo rendering = {
		.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea = { .extent = extent },
		.layerCount = 1,
		.pDepthAttachment = &depth_attachment,
	};
	vkCmdBeginRendering(command, &rendering);

	const VkViewport viewport = { 0, 0, float(extent.width), float(extent.height), 0, 1 };
	const VkRect2D scissor = { .extent = extent };
	vkCmdSetViewport(command, 0, 1, &viewport);
	vkCmdSetScissor(command, 0, 1, &scissor);
	vkCmdSetDepthBias(command, constant_bias, 0.0f, slope_bias);
}

void ShadowMap::end(VkCommandBuffer command) {
	vkCmdEndRendering(command);
	transition(command, image, write_layout, read_layout, depth_stages, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
	           VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT);
	ready_to_sample = true;
}

}
