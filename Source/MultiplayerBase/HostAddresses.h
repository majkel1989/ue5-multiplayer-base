#pragma once

#include "CoreMinimal.h"

/**
 * The IPv4 addresses of every network adapter that is up. The engine's own list (GetLocalAdapterAddresses) has
 * only Ethernet and Wi-Fi, so it misses a VPN such as Tailscale.
 */
TArray<FString> GetHostAddresses();
