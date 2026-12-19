/*
 * wave1_clk.c â€” Wave 1 foundational MT6893 clock/CCF, infracfg, pericfg and apmixedsys driver stub/shim
 * Compatible with Linux 6.18 (android17-6.18) GKI.
 * Built with ccflags-y += -Wno-missing-prototypes.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/io.h>

#define DRV_NAME "wave1-mt6893-clk"

/* DTB Register Bases extracted from dtb_flat_0_64.dtb */
#define INFRACFG_AO_BASE 0x10001000
#define INFRACFG_MEM_BASE 0x10002000
#define PERICFG_BASE     0x10003000
#define REG_SIZE         0x1000

static void __iomem *infracfg_ao_base __maybe_unused;
static void __iomem *pericfg_base __maybe_unused;

static const struct of_device_id wave1_clk_of_match[] = {
    { .compatible = "mediatek,mt6893-infracfg_ao", },
    { .compatible = "mediatek,mt8192-pericfg", },
    { .compatible = "mediatek,clk-bring-up", },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, wave1_clk_of_match);

static int wave1_clk_probe(struct platform_device *pdev)
{
    struct resource *res;
    
    dev_info(&pdev->dev, "Wave 1 MT6893 clock/infracfg driver probing...\n");

    res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
    if (res) {
        dev_info(&pdev->dev, "Found reg base: 0x%llx - 0x%llx\n", 
                 (unsigned long long)res->start, (unsigned long long)res->end);
    }

    return 0;
}

static void wave1_clk_remove(struct platform_device *pdev)
{
    dev_info(&pdev->dev, "Wave 1 MT6893 clock driver removed.\n");
}

static struct platform_driver wave1_clk_driver = {
    .probe = wave1_clk_probe,
    .remove = wave1_clk_remove,
    .driver = {
        .name = DRV_NAME,
        .of_match_table = wave1_clk_of_match,
    },
};

module_platform_driver(wave1_clk_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Transsion / MediaTek GKI Porting Team");
MODULE_DESCRIPTION("Wave 1 MT6893 Clock, Infracfg and Pericfg Driver for Linux 6.18");
