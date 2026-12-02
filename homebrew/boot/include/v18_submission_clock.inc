struct SubmissionClock {
  VkQueryPool pool{};
  PFN_vkCmdWriteTimestamp stamp{};
  PFN_vkGetQueryPoolResults results{};
  uint64_t pending{};
  uint64_t mask{};
  double period{};
  bool initialized{};

  void Init(const ui::vulkan::VulkanDevice& gpu) {
    initialized = true;
    const auto& api = gpu.vulkan_instance()->functions();
    uint32_t count = 0;
    api.vkGetPhysicalDeviceQueueFamilyProperties(gpu.physical_device(), &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    api.vkGetPhysicalDeviceQueueFamilyProperties(gpu.physical_device(), &count, families.data());
    if (gpu.queue_family_graphics_compute() >= count) return;
    const auto bits = families[gpu.queue_family_graphics_compute()].timestampValidBits;
    if (!bits || bits > 64) return;
    mask = UINT64_MAX >> (64 - bits);
    VkPhysicalDeviceProperties properties;
    api.vkGetPhysicalDeviceProperties(gpu.physical_device(), &properties);
    const double requested_period = REXCVAR_GET(mindover_gpu_timestamp_period_ns);
    period = std::isfinite(requested_period) && requested_period > 0.0
                 ? requested_period
                 : properties.limits.timestampPeriod;
    // Keep both the raw Vulkan ticks and the period used to convert them. Mesa's
    // Horizon NVK advertises 1 ns/tick in the audited revision, while another
    // Switch port measured a different effective period; don't hide that
    // distinction inside a single "GPU ms" number.
    stamp = reinterpret_cast<PFN_vkCmdWriteTimestamp>(api.vkGetDeviceProcAddr(gpu.device(), "vkCmdWriteTimestamp"));
    results = reinterpret_cast<PFN_vkGetQueryPoolResults>(api.vkGetDeviceProcAddr(gpu.device(), "vkGetQueryPoolResults"));
    if (!stamp || !results || period <= 0) return;
    VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    info.queryType = VK_QUERY_TYPE_TIMESTAMP;
    info.queryCount = 2;
    VkQueryPool created{};
    if (gpu.functions().vkCreateQueryPool(gpu.device(), &info, nullptr, &created) == VK_SUCCESS)
      pool = created;
  }
};
// The command processor creates, records and destroys its context on the GPU worker.
static thread_local SubmissionClock submission_clock;
