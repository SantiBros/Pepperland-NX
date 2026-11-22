// shstat: compiles a translated pixel shader (SPIR-V) with a real Vulkan driver and prints the
// driver's own statistics for it (VK_KHR_pipeline_executable_properties).
//
// Made for NVK + NAK on the nouveau drm-shim, so the Switch's compiler (Maxwell, GM20B) can be
// measured on the PC without the console:
//   LD_PRELOAD=libnouveau_noop_drm_shim.so NOUVEAU_CHIPSET=12b VK_ICD_FILENAMES=nvk.json \
//     shstat ps.spv [spec_id=value ...]
//
// The descriptor set layouts come from the shader's own decorations (no knowledge of the
// translator), a minimal vertex shader writes only the position, and the colour outputs get
// RGBA8 attachments.
#include <vulkan/vulkan.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {

std::vector<uint32_t> ReadWords(const char* path) {
  std::vector<uint32_t> words;
  FILE* f = std::fopen(path, "rb");
  if (!f) return words;
  std::fseek(f, 0, SEEK_END);
  long size = std::ftell(f);
  std::fseek(f, 0, SEEK_SET);
  words.resize(size_t(size) / 4);
  if (std::fread(words.data(), 4, words.size(), f) != words.size()) words.clear();
  std::fclose(f);
  return words;
}

struct Binding {
  uint32_t set = 0, binding = 0, count = 1;
  VkDescriptorType type = VK_DESCRIPTOR_TYPE_MAX_ENUM;
};

struct Reflection {
  std::vector<Binding> bindings;
  uint32_t color_outputs = 0;  // bit per location
  bool writes_depth = false;
  bool uses_push_constants = false;
};

Reflection Reflect(const std::vector<uint32_t>& w) {
  Reflection out;
  std::map<uint32_t, uint32_t> set_of, binding_of, location_of;
  std::map<uint32_t, uint32_t> builtin_of;
  std::map<uint32_t, bool> block, buffer_block;
  struct Type { uint32_t op = 0; std::vector<uint32_t> ops; };
  std::map<uint32_t, Type> types;
  std::map<uint32_t, uint32_t> constants;
  struct Var { uint32_t id, type, storage; };
  std::vector<Var> vars;
  for (size_t i = 5; i < w.size();) {
    const uint32_t op = w[i] & 0xFFFF, len = w[i] >> 16;
    if (!len) break;
    const uint32_t* a = &w[i + 1];
    switch (op) {
      case 71:  // OpDecorate
        if (a[1] == 34) set_of[a[0]] = a[2];
        if (a[1] == 33) binding_of[a[0]] = a[2];
        if (a[1] == 30) location_of[a[0]] = a[2];
        if (a[1] == 11) builtin_of[a[0]] = a[2];
        if (a[1] == 2) block[a[0]] = true;
        if (a[1] == 3) buffer_block[a[0]] = true;
        break;
      case 43:  // OpConstant
        constants[a[1]] = a[2];
        break;
      case 59:  // OpVariable
        vars.push_back({a[1], a[0], a[2]});
        break;
      default:
        if ((op >= 19 && op <= 39) || op == 322) {  // OpType*
          Type t;
          t.op = op;
          t.ops.assign(a + 1, a + len - 1);
          types[a[0]] = t;
        }
    }
    i += len;
  }
  for (const Var& v : vars) {
    auto ptr = types.find(v.type);
    if (ptr == types.end() || ptr->second.op != 32) continue;  // OpTypePointer
    uint32_t pointee = ptr->second.ops[1];
    if (v.storage == 3) {  // Output
      if (builtin_of.count(v.id) && builtin_of[v.id] == 22) out.writes_depth = true;  // FragDepth
      if (location_of.count(v.id)) out.color_outputs |= 1u << location_of[v.id];
      continue;
    }
    if (v.storage == 9) {
      out.uses_push_constants = true;
      continue;
    }
    if (!set_of.count(v.id)) continue;
    Binding b;
    b.set = set_of[v.id];
    b.binding = binding_of[v.id];
    const Type* t = &types[pointee];
    if (t->op == 28) {  // OpTypeArray
      b.count = constants[t->ops[1]];
      pointee = t->ops[0];
      t = &types[pointee];
    } else if (t->op == 29) {  // OpTypeRuntimeArray
      b.count = 1;
      pointee = t->ops[0];
      t = &types[pointee];
    }
    if (v.storage == 0) {  // UniformConstant
      if (t->op == 26) b.type = VK_DESCRIPTOR_TYPE_SAMPLER;
      if (t->op == 27) b.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
      if (t->op == 25) {  // OpTypeImage: sampled type, dim, depth, arrayed, ms, sampled, format
        const bool buffer = t->ops[1] == 5;
        const bool storage = t->ops[5] == 2;
        b.type = buffer ? (storage ? VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER
                                   : VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER)
                        : (storage ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE
                                   : VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE);
      }
    } else if (v.storage == 2) {  // Uniform
      b.type = buffer_block.count(pointee) ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
                                           : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    } else if (v.storage == 12) {  // StorageBuffer
      b.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    }
    if (b.type != VK_DESCRIPTOR_TYPE_MAX_ENUM) out.bindings.push_back(b);
  }
  return out;
}

#define CHECK(x)                                                     \
  do {                                                               \
    VkResult r_ = (x);                                               \
    if (r_ != VK_SUCCESS) {                                          \
      std::fprintf(stderr, "%s failed: %d\n", #x, int(r_));          \
      std::exit(1);                                                  \
    }                                                                \
  } while (0)

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: shstat vs.spv ps.spv [spec_id=value ...]\n");
    return 2;
  }
  std::vector<uint32_t> vs_words = ReadWords(argv[1]);
  std::vector<uint32_t> ps_words = ReadWords(argv[2]);
  if (vs_words.empty() || ps_words.empty()) {
    std::fprintf(stderr, "cannot read the shaders\n");
    return 1;
  }
  std::vector<VkSpecializationMapEntry> spec_entries;
  std::vector<uint32_t> spec_data;
  for (int i = 3; i < argc; ++i) {
    unsigned id = 0, value = 0;
    if (std::sscanf(argv[i], "%u=%i", &id, reinterpret_cast<int*>(&value)) == 2) {
      spec_entries.push_back({id, uint32_t(spec_data.size() * 4), 4});
      spec_data.push_back(value);
    }
  }

  VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.apiVersion = VK_API_VERSION_1_3;
  VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  ici.pApplicationInfo = &app;
  VkInstance instance;
  CHECK(vkCreateInstance(&ici, nullptr, &instance));
  uint32_t count = 0;
  vkEnumeratePhysicalDevices(instance, &count, nullptr);
  if (!count) {
    std::fprintf(stderr, "no Vulkan device\n");
    return 1;
  }
  std::vector<VkPhysicalDevice> pds(count);
  vkEnumeratePhysicalDevices(instance, &count, pds.data());
  VkPhysicalDevice pd = pds[0];
  VkPhysicalDeviceProperties props;
  vkGetPhysicalDeviceProperties(pd, &props);

  // Every feature the device has, plus the executable statistics.
  VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR exec_features = {
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_EXECUTABLE_PROPERTIES_FEATURES_KHR};
  VkPhysicalDeviceVulkan13Features f13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
  f13.pNext = &exec_features;
  VkPhysicalDeviceVulkan12Features f12 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
  f12.pNext = &f13;
  VkPhysicalDeviceVulkan11Features f11 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
  f11.pNext = &f12;
  VkPhysicalDeviceFeatures2 features = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
  features.pNext = &f11;
  vkGetPhysicalDeviceFeatures2(pd, &features);
  // The game's device (rex::ui::vulkan) asks for robustBufferAccess and nullDescriptor only, not
  // the rest of robustness2: SHSTAT_ROBUST=0 turns robustBufferAccess off to compare.
  if (const char* robust = std::getenv("SHSTAT_ROBUST")) {
    features.features.robustBufferAccess = robust[0] == '1' ? features.features.robustBufferAccess
                                                            : VK_FALSE;
  }
  if (!exec_features.pipelineExecutableInfo) {
    std::fprintf(stderr, "%s has no pipeline executable statistics\n", props.deviceName);
    return 1;
  }
  float priority = 1.0f;
  VkDeviceQueueCreateInfo qci = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  qci.queueCount = 1;
  qci.pQueuePriorities = &priority;
  const char* extensions[] = {VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME,
                              VK_EXT_PIPELINE_ROBUSTNESS_EXTENSION_NAME};
  VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  dci.pNext = &features;
  dci.queueCreateInfoCount = 1;
  dci.pQueueCreateInfos = &qci;
  dci.enabledExtensionCount = 2;
  dci.ppEnabledExtensionNames = extensions;
  VkDevice device;
  CHECK(vkCreateDevice(pd, &dci, nullptr, &device));

  // Set layouts from both shaders' decorations.
  Reflection ps = Reflect(ps_words);
  Reflection vs = Reflect(vs_words);
  std::map<uint32_t, std::map<uint32_t, VkDescriptorSetLayoutBinding>> sets;
  auto add = [&](const Reflection& r, VkShaderStageFlags stage) {
    for (const Binding& b : r.bindings) {
      VkDescriptorSetLayoutBinding& lb = sets[b.set][b.binding];
      lb.binding = b.binding;
      lb.descriptorType = b.type;
      lb.descriptorCount = b.count > lb.descriptorCount ? b.count : lb.descriptorCount;
      lb.stageFlags |= stage;
    }
  };
  add(vs, VK_SHADER_STAGE_VERTEX_BIT);
  add(ps, VK_SHADER_STAGE_FRAGMENT_BIT);
  uint32_t set_count = sets.empty() ? 0 : sets.rbegin()->first + 1;
  std::vector<VkDescriptorSetLayout> layouts(set_count);
  for (uint32_t s = 0; s < set_count; ++s) {
    std::vector<VkDescriptorSetLayoutBinding> list;
    for (auto& kv : sets[s]) list.push_back(kv.second);
    VkDescriptorSetLayoutCreateInfo lci = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    lci.bindingCount = uint32_t(list.size());
    lci.pBindings = list.data();
    CHECK(vkCreateDescriptorSetLayout(device, &lci, nullptr, &layouts[s]));
  }
  VkPushConstantRange push = {VK_SHADER_STAGE_ALL_GRAPHICS, 0, 128};
  VkPipelineLayoutCreateInfo plci = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  plci.setLayoutCount = set_count;
  plci.pSetLayouts = layouts.data();
  plci.pushConstantRangeCount = (ps.uses_push_constants || vs.uses_push_constants) ? 1 : 0;
  plci.pPushConstantRanges = &push;
  VkPipelineLayout layout;
  CHECK(vkCreatePipelineLayout(device, &plci, nullptr, &layout));

  VkShaderModule modules[2];
  for (int i = 0; i < 2; ++i) {
    const std::vector<uint32_t>& code = i ? ps_words : vs_words;
    VkShaderModuleCreateInfo smci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    smci.codeSize = code.size() * 4;
    smci.pCode = code.data();
    CHECK(vkCreateShaderModule(device, &smci, nullptr, &modules[i]));
  }
  VkSpecializationInfo spec = {uint32_t(spec_entries.size()), spec_entries.data(),
                               spec_data.size() * 4, spec_data.data()};
  VkPipelineShaderStageCreateInfo stages[2] = {};
  for (int i = 0; i < 2; ++i) {
    stages[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
    stages[i].module = modules[i];
    stages[i].pName = "main";
    stages[i].pSpecializationInfo = (i && !spec_entries.empty()) ? &spec : nullptr;
  }
  VkPipelineVertexInputStateCreateInfo vi = {
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  VkPipelineInputAssemblyStateCreateInfo ia = {
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vp.viewportCount = 1;
  vp.scissorCount = 1;
  VkPipelineRasterizationStateCreateInfo rs = {
      VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rs.lineWidth = 1.0f;
  VkPipelineMultisampleStateCreateInfo ms = {
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  VkPipelineDepthStencilStateCreateInfo ds = {
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
  uint32_t color_count = 0;
  for (uint32_t m = ps.color_outputs; m; m >>= 1) ++color_count;
  std::vector<VkPipelineColorBlendAttachmentState> blend(color_count);
  std::vector<VkFormat> formats(color_count, VK_FORMAT_R8G8B8A8_UNORM);
  for (auto& b : blend) b.colorWriteMask = 0xF;
  VkPipelineColorBlendStateCreateInfo cb = {
      VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = color_count;
  cb.pAttachments = blend.data();
  VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dy = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dy.dynamicStateCount = 2;
  dy.pDynamicStates = dyn;
  VkPipelineRenderingCreateInfo rendering = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
  rendering.colorAttachmentCount = color_count;
  rendering.pColorAttachmentFormats = formats.data();
  rendering.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT_S8_UINT;
  rendering.stencilAttachmentFormat = VK_FORMAT_D32_SFLOAT_S8_UINT;
  // SHSTAT_UBO_ROBUST=0: robust buffer access for everything except uniform buffers, as the
  // renderer asks with VK_EXT_pipeline_robustness.
  VkPipelineRobustnessCreateInfoEXT robustness = {
      VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT};
  robustness.storageBuffers = VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_DEVICE_DEFAULT_EXT;
  robustness.uniformBuffers = VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_DISABLED_EXT;
  robustness.vertexInputs = VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_DEVICE_DEFAULT_EXT;
  robustness.images = VK_PIPELINE_ROBUSTNESS_IMAGE_BEHAVIOR_DEVICE_DEFAULT_EXT;
  const char* ubo_robust = std::getenv("SHSTAT_UBO_ROBUST");
  if (ubo_robust && ubo_robust[0] == '0') rendering.pNext = &robustness;
  VkGraphicsPipelineCreateInfo gpci = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gpci.pNext = &rendering;
  gpci.flags = VK_PIPELINE_CREATE_CAPTURE_STATISTICS_BIT_KHR;
  gpci.stageCount = 2;
  gpci.pStages = stages;
  gpci.pVertexInputState = &vi;
  gpci.pInputAssemblyState = &ia;
  gpci.pViewportState = &vp;
  gpci.pRasterizationState = &rs;
  gpci.pMultisampleState = &ms;
  gpci.pDepthStencilState = &ds;
  gpci.pColorBlendState = &cb;
  gpci.pDynamicState = &dy;
  gpci.layout = layout;
  VkPipeline pipeline;
  CHECK(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &gpci, nullptr, &pipeline));

  auto get_props = reinterpret_cast<PFN_vkGetPipelineExecutablePropertiesKHR>(
      vkGetDeviceProcAddr(device, "vkGetPipelineExecutablePropertiesKHR"));
  auto get_stats = reinterpret_cast<PFN_vkGetPipelineExecutableStatisticsKHR>(
      vkGetDeviceProcAddr(device, "vkGetPipelineExecutableStatisticsKHR"));
  VkPipelineInfoKHR pinfo = {VK_STRUCTURE_TYPE_PIPELINE_INFO_KHR};
  pinfo.pipeline = pipeline;
  uint32_t exec_count = 0;
  get_props(device, &pinfo, &exec_count, nullptr);
  std::vector<VkPipelineExecutablePropertiesKHR> execs(
      exec_count, {VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_PROPERTIES_KHR});
  get_props(device, &pinfo, &exec_count, execs.data());
  for (uint32_t e = 0; e < exec_count; ++e) {
    // SHSTAT_STAGE=vertex reports the vertex shader (give a real VS and fs.spv) instead.
    const char* want = std::getenv("SHSTAT_STAGE");
    const VkShaderStageFlags stage = (want && want[0] == 'v') ? VK_SHADER_STAGE_VERTEX_BIT
                                                              : VK_SHADER_STAGE_FRAGMENT_BIT;
    if (!(execs[e].stages & stage)) continue;
    VkPipelineExecutableInfoKHR einfo = {VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_INFO_KHR};
    einfo.pipeline = pipeline;
    einfo.executableIndex = e;
    uint32_t stat_count = 0;
    get_stats(device, &einfo, &stat_count, nullptr);
    std::vector<VkPipelineExecutableStatisticKHR> stats(
        stat_count, {VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_STATISTIC_KHR});
    get_stats(device, &einfo, &stat_count, stats.data());
    std::printf("%s", stage == VK_SHADER_STAGE_VERTEX_BIT ? argv[1] : argv[2]);
    for (const auto& s : stats) {
      std::printf(" | %s: %llu", s.name, (unsigned long long)s.value.u64);
    }
    std::printf("\n");
  }
  return 0;
}
