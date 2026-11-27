#ifndef _GAS_INCLUDE_RENDERING_VK_PIPELINE_H
#define _GAS_INCLUDE_RENDERING_VK_PIPELINE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loading.h"
#include "devices.h"
#include "shaders.h"

#define _GAS_VK_PIPELINE_FUNCS(X) \
    X(vkCreateGraphicsPipelines) \
    X(vkCreateComputePipelines) \
    X(vkDestroyPipeline) \
    X(vkCreatePipelineLayout) \
    X(vkDestroyPipelineLayout) \
    X(vkCreateRenderPass) \
    X(vkDestroyRenderPass)

/**
 * @struct gas_vk_pipeline_funcs
 * @brief Every function required for Vulkan pipelines.
*/
typedef struct gas_vk_pipeline_funcs {
    #define X(name) PFN_##name name;
    _GAS_VK_PIPELINE_FUNCS(X)
    #undef X
} gas_vk_pipeline_funcs;

/**
 * @brief Loads every function needed for pipelines.
 *
 * @param[in] device The device to use for loading functions.
 * @return The loaded pipeline functions.
*/
gas_vk_pipeline_funcs gas_vk_discover_pipeline_funcs(gas_vk_device* device);

/**
 * @struct gas_vk_pipeline_layout
 * @brief Represents a layout used to create a pipeline.
*/
typedef struct gas_vk_pipeline_layout {
    /**< The device used to create/destroy the layout. */
    gas_vk_device* device;
    /**< The functions for the layout. */
    gas_vk_pipeline_funcs* funcs;

    /**< Vulkan pipeline layout. */
    VkPipelineLayout layout;
} gas_vk_pipeline_layout;

/**
 * @struct gas_vk_render_pass
 * @brief Represents a render pass to create a graphics pipeline.
*/
typedef struct gas_vk_render_pass {
    /**< The device used to create/destroy the render pass. */
    gas_vk_device* device;
    /**< The functions for the render pass. */
    gas_vk_pipeline_funcs* funcs;

    /**< Vulkan render pass. */
    VkRenderPass pass;
} gas_vk_render_pass;

/**
 * @brief Creates a layout used to create pipelines.
 * 
 * @param[in] device The device used to create the layout.
 * @param[in] num_set_layouts The amount of set layouts for the pipeline.
 * @param[in] set_layouts An array of set layouts of size num_set_layouts.
 * @param[in] funcs The pipeline functions to use.
 * @return The created layout.
*/
gas_vk_pipeline_layout gas_vk_create_pipeline_layout(gas_vk_device* device, size_t num_set_layouts, VkDescriptorSetLayout* set_layouts, gas_vk_pipeline_funcs* funcs);

/**
 * @brief Deletes a pipeline layout after it is used to create a pipeline.
 *
 * @param[in] layout The layout to delete.
*/
void gas_vk_delete_pipeline_layout(gas_vk_pipeline_layout* layout);

/**
 * @brief Creates a render pass used to create graphics pipelines.
 *
 * @param[in] device The device used to create the layout.
 * @param[in] funcs The pipeline functions to use.
 * @return The created render pass.
*/
gas_vk_render_pass gas_vk_create_render_pass(gas_vk_device* device, gas_vk_pipeline_funcs* funcs);

/**
 * @brief Deletes a render pass after it is used to create a graphics pipeline.
 *
 * @param[in] render_pass The render pass to delete.
*/
void gas_vk_delete_render_pass(gas_vk_render_pass* render_pass);

/**
 * @struct gas_vk_vertex_attribute
 * @brief Represents a single attribute that can be passed into a vertex shader.
*/
typedef struct gas_vk_vertex_attribute {
    /**< Vulkan format of attribute. */
    VkFormat format;
    /**< Offset into vertex data in bytes. */
    uint32_t offset;
    /**> Location number, same as in shader. */
    uint32_t location;
} gas_vk_vertex_attribute;

/**
 * @struct gas_vk_vertex_layout
 * @brief Represents a layout for a vertex shader.
*/
typedef struct gas_vk_vertex_layout {
    /**< The stride in bytes between each attribute. */
    uint32_t stride;
    /**< The amount of attributes. */
    uint32_t attribute_count;
    /**< Array of attributes of size attribute_count. */
    gas_vk_vertex_attribute* attributes;
} gas_vk_vertex_layout;

/**
 * @struct gas_vk_graphics_pipeline
 * @brief Represents a pipeline used to render graphics.
*/
typedef struct gas_vk_graphics_pipeline {
    /**< Pipeline functions used. */
    gas_vk_pipeline_funcs* funcs;
    /**< The device to create/destroy the pipeline. */
    gas_vk_device* device;

    /**< Pipeline layout used. */
    gas_vk_pipeline_layout* layout;
    /**< Render pass used. */
    gas_vk_render_pass* render_pass;
    /**< Vulkan pipeline. */
    VkPipeline pipeline;
} gas_vk_graphics_pipeline;

/**
 * @struct gas_vk_compute_pipeline
 * @brief Represents a pipeline used to compute data.
*/
typedef struct gas_vk_compute_pipeline {
    /**< Pipeline functions used. */
    gas_vk_pipeline_funcs* funcs;
    /**< The device to create/destroy the pipeline. */
    gas_vk_device* device;

    /**< Pipeline layout used. */
    gas_vk_pipeline_layout* layout;
    /**< Vulkan pipeline. */
    VkPipeline pipeline;
} gas_vk_compute_pipeline;

/**
 * @enum gas_vk_pipeline_type
 * @brief Represents a type of pipeline.
*/
typedef enum gas_vk_pipeline_type {
    /**< Pipeline used for rendering. */
    GAS_VK_GRAPHICS_PIPELINE,
    /**< Pipeline used for computation. */
    GAS_VK_COMPUTE_PIPELINE,
} gas_vk_pipeline_type;

/**
 * @struct gas_vk_pipeline
 * @brief Represents any pipeline - graphics or compute.
*/
typedef struct gas_vk_pipeline {
    /**< The type of pipeline active. */
    gas_vk_pipeline_type type;
    /**< Actual pipeline data. */
    union {
	gas_vk_graphics_pipeline graphics;
	gas_vk_compute_pipeline compute;
    };
} gas_vk_pipeline;

/**
 * @brief Creates a graphics pipeline.
 *
 * @param[in] device The device used to create the pipeline.
 * @param[in] layout The layout used for the pipeline, is deleted with the pipeline.
 * @param[in] render_pass The render pass used for the pipeline, is deleted with the pipeline.
 * @param[in] vertex_layout The layout for the vertex shader input.
 * @param[in] vert The vertex shader used, is not deleted.
 * @param[in] frag The fragment shader used, is not deleted.
 * @param[in] width The width of the rendering surface.
 * @param[in] height The height of the rendering surface.
 * @param[in] funcs The functions used for the pipeline.
 * @return The created graphics pipeline.
*/
gas_vk_pipeline gas_vk_create_graphics_pipeline(gas_vk_device* device, gas_vk_pipeline_layout* layout, gas_vk_render_pass* render_pass, gas_vk_vertex_layout* vertex_layout, gas_vk_shader* vert, gas_vk_shader* frag, int width, int height, gas_vk_pipeline_funcs* funcs);

/**
 * @brief Creates a compute pipeline.
 *
 * @param[in] device The device used to create the pipeline.
 * @param[in] layout The layout used for the pipeline, is deleted with the pipeline.
 * @param[in] comp The compute shader used, is not deleted.
 * @param[in] funcs The functions used for the pipeline.
 * @return The created compute pipeline.
*/
gas_vk_pipeline gas_vk_create_compute_pipeline(gas_vk_device* device, gas_vk_pipeline_layout* layout, gas_vk_shader* comp, gas_vk_pipeline_funcs* funcs);

/**
 * @brief Deletes any pipeline, layouts and render passes are deleted with the pipeline.
 *
 * @param[in] pipeline The pipeline to delete.
*/
void gas_vk_delete_pipeline(gas_vk_pipeline* pipeline);

#endif
