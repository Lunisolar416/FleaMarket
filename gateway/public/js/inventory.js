"use strict";

const LOGIN_PAGE = "/index.html";

const CONFIG = {
    profileApi: "/api/user/profile",
    inventoryApi: "/api/inventory"
};

let inventoryLoading = false;
let profileLoading = false;
let redirecting = false;
let eventsBound = false;

/**
 * 格式化数字。
 */
function formatNumber(value) {
    const number = Number(value);
    return (Number.isFinite(number) ? number : 0).toLocaleString("en-US");
}

/**
 * 清除本地认证信息。
 */
function clearAuth() {
    localStorage.removeItem("token");

    document.cookie =
        "token=; Path=/; Max-Age=0; SameSite=Lax";

    document.cookie =
        "token=; Path=/; Max-Age=0; SameSite=None; Secure";
}

/**
 * 跳转登录页。
 */
function redirectToLogin() {
    if (redirecting) {
        return;
    }

    redirecting = true;
    clearAuth();
    window.location.replace(LOGIN_PAGE);
}

/**
 * 统一 API 请求。
 */
async function apiFetch(url, options = {}) {
    const headers = {
        ...(options.headers || {})
    };

    if (!Object.keys(headers).some(
        key => key.toLowerCase() === "authorization"
    )) {
        const token = localStorage.getItem("token");

        if (token) {
            headers.Authorization = "Bearer " + token;
        }
    }

    if (
        options.body &&
        !Object.keys(headers).some(
            key => key.toLowerCase() === "content-type"
        )
    ) {
        headers["Content-Type"] = "application/json";
    }

    const res = await fetch(url, {
        ...options,
        credentials: "include",
        headers
    });

    if (res.status === 401) {
        redirectToLogin();
        throw new Error("unauthorized");
    }

    return res;
}

/**
 * 加载用户资料。
 *
 * 注意：
 * 1. 不在普通网络错误时直接清除 Token。
 * 2. 只有明确收到 401 才由 apiFetch 处理登录失效。
 * 3. 接口错误会在页面上显示，方便排查。
 */
async function loadUserProfile() {
    if (profileLoading || redirecting) {
        return;
    }

    profileLoading = true;

    const nicknameElement = document.getElementById("nickname");
    const avatarElement = document.getElementById("avatar");
    const levelElement = document.getElementById("level");
    const balanceElement = document.getElementById("balanceValue");

    try {
        console.log("[Profile] 开始请求用户信息");

        const res = await apiFetch(CONFIG.profileApi, {
            method: "GET"
        });

        if (!res.ok) {
            throw new Error(
                "获取用户信息失败，HTTP 状态码：" + res.status
            );
        }

        const json = await res.json();

        console.log("[Profile] API 响应：", json);

        if (!json.success || !json.data) {
            throw new Error(json.message || "用户信息响应格式无效");
        }

        const user = json.data;
        const nickname = user.nickname || "未知干员";

        nicknameElement.textContent = nickname;
        avatarElement.textContent = nickname.charAt(0).toUpperCase();

        levelElement.textContent =
            user.level != null ? "LEVEL " + user.level : "OPERATOR";

        balanceElement.textContent =
            formatNumber(user.roubles ?? 0);

        console.log("[Profile] 用户信息更新成功：", {
            nickname: nicknameElement.textContent,
            level: levelElement.textContent,
            balance: balanceElement.textContent
        });

    } catch (err) {
        if (err.message === "unauthorized") {
            return;
        }

        console.error("[Profile] 获取用户信息失败：", err);

        nicknameElement.textContent = "加载失败";
        avatarElement.textContent = "?";
        levelElement.textContent = "--";
        balanceElement.textContent = "--";

    } finally {
        profileLoading = false;
    }
}

/**
 * 解析仓库数据。
 *
 * 预期结构：
 * {
 *   "success": true,
 *   "data": {
 *     "width": 10,
 *     "height": 10,
 *     "items": [
 *       {
 *         "id": 1,
 *         "name": "物品名称",
 *         "x": 0,
 *         "y": 0,
 *         "width": 1,
 *         "height": 1,
 *         "icon": "/images/item.png"
 *       }
 *     ]
 *   }
 * }
 */
function normalizeInventory(json) {
    const data = json.data;

    if (!data || !Array.isArray(data.items)) {
        throw new Error("仓库数据格式错误：缺少 items 数组");
    }

    const width = Number(data.width);
    const height = Number(data.height);

    if (
        !Number.isSafeInteger(width) ||
        !Number.isSafeInteger(height) ||
        width < 1 ||
        height < 1 ||
        width * height > 10000
    ) {
        throw new Error("仓库宽度或高度不合法");
    }

    const occupiedCells = new Set();

    const items = data.items.map(item => {
        const normalized = {
            ...item,
            x: Number(item.x),
            y: Number(item.y),
            width: Number(item.width),
            height: Number(item.height)
        };

        if (
            !Number.isSafeInteger(normalized.x) ||
            !Number.isSafeInteger(normalized.y) ||
            !Number.isSafeInteger(normalized.width) ||
            !Number.isSafeInteger(normalized.height) ||
            normalized.x < 0 ||
            normalized.y < 0 ||
            normalized.width < 1 ||
            normalized.height < 1 ||
            normalized.x + normalized.width > width ||
            normalized.y + normalized.height > height
        ) {
            throw new Error(
                "物品位置或尺寸超出仓库范围：" +
                (item.name || item.id || "未知物品")
            );
        }

        // 检查物品之间是否重叠。
        for (let y = normalized.y;
             y < normalized.y + normalized.height;
             ++y) {
            for (let x = normalized.x;
                 x < normalized.x + normalized.width;
                 ++x) {
                const key = `${x},${y}`;

                if (occupiedCells.has(key)) {
                    throw new Error(
                        `仓库物品位置重叠：${item.name || item.id || "未知物品"}`
                    );
                }

                occupiedCells.add(key);
            }
        }

        return normalized;
    });

    return {
        width,
        height,
        items
    };
}

/**
 * 渲染二维仓库。
 */
function renderWarehouse(inventory) {
    const grid = document.getElementById("warehouseGrid");
    const { width, height, items } = inventory;

    grid.replaceChildren();

    grid.style.gridTemplateColumns =
        `repeat(${width}, var(--cell-size))`;

    grid.style.gridTemplateRows =
        `repeat(${height}, var(--cell-size))`;

    // 创建基础网格。
    for (let y = 0; y < height; ++y) {
        for (let x = 0; x < width; ++x) {
            const cell = document.createElement("div");

            cell.className = "grid-cell";
            cell.dataset.x = String(x);
            cell.dataset.y = String(y);
            cell.title = `格子 (${x + 1}, ${y + 1})`;

            grid.appendChild(cell);
        }
    }

    // 将物品放置到对应坐标。
    for (const item of items) {
        const element = document.createElement("div");

        element.className = "grid-item";
        element.dataset.itemId = String(item.id ?? "");
        element.title =
            `${item.name || "未知物品"} (${item.width}×${item.height})`;

        element.style.gridColumn =
            `${item.x + 1} / span ${item.width}`;

        element.style.gridRow =
            `${item.y + 1} / span ${item.height}`;

        if (item.icon) {
            const image = document.createElement("img");

            image.src = item.icon;
            image.alt = item.name || "物品";
            image.draggable = false;

            image.addEventListener("error", () => {
                image.remove();
                element.textContent = item.name || "未知物品";
            }, { once: true });

            element.appendChild(image);
        } else {
            element.textContent = item.name || "未知物品";
        }

        grid.appendChild(element);
    }

    const totalCells = width * height;

    const usedCells = items.reduce(
        (sum, item) => sum + item.width * item.height,
        0
    );

    document.getElementById("totalCapacity").textContent =
        formatNumber(totalCells);

    document.getElementById("usedCapacity").textContent =
        formatNumber(usedCells);

    document.getElementById("itemSummary").textContent =
        `物品数量：${formatNumber(items.length)}，` +
        `占用格子：${formatNumber(usedCells)}`;

    document.getElementById("inventoryStatus").textContent =
        "ONLINE";

    document.getElementById("capacityFill").style.width =
        `${Math.min(100, usedCells / totalCells * 100)}%`;
}

/**
 * 加载仓库。
 */
async function loadInventory() {
    if (inventoryLoading || redirecting) {
        return;
    }

    inventoryLoading = true;

    const refreshBtn = document.getElementById("refreshBtn");

    if (refreshBtn) {
        refreshBtn.disabled = true;
    }

    document.getElementById("inventoryStatus").textContent =
        "LOADING";

    try {
        console.log("[Inventory] 开始请求仓库数据");

        const res = await apiFetch(CONFIG.inventoryApi, {
            method: "GET"
        });

        if (!res.ok) {
            throw new Error(
                "加载仓库失败，HTTP 状态码：" + res.status
            );
        }

        const json = await res.json();

        console.log("[Inventory] API 响应：", json);

        if (json.success === false) {
            throw new Error(json.message || "加载仓库失败");
        }

        const inventory = normalizeInventory(json);

        renderWarehouse(inventory);

    } catch (err) {
        if (err.message === "unauthorized") {
            return;
        }

        console.error("[Inventory] 加载仓库失败：", err);

        document.getElementById("inventoryStatus").textContent =
            "ERROR";

        document.getElementById("itemSummary").textContent =
            err.message || "加载仓库失败，请稍后重试。";

    } finally {
        inventoryLoading = false;

        if (refreshBtn && !redirecting) {
            refreshBtn.disabled = false;
        }
    }
}

/**
 * 绑定页面事件。
 */
function bindEvents() {
    if (eventsBound) {
        return;
    }

    const refreshBtn = document.getElementById("refreshBtn");
    const logoutBtn = document.getElementById("logoutBtn");

    if (refreshBtn) {
        refreshBtn.addEventListener("click", loadInventory);
    }

    if (logoutBtn) {
        logoutBtn.addEventListener("click", async () => {
            if (!confirm("确定要退出登录吗？")) {
                return;
            }

            try {
                await fetch("/api/logout", {
                    method: "POST",
                    credentials: "include",
                    headers: {
                        "Authorization":
                            "Bearer " + (localStorage.getItem("token") || "")
                    }
                });
            } catch (err) {
                console.warn("[Auth] 登出请求失败：", err);
            } finally {
                redirectToLogin();
            }
        });
    }

    eventsBound = true;
}

/**
 * 初始化页面。
 *
 * 兼容 DOM 尚未加载完成和已经加载完成两种情况。
 */
function initInventoryPage() {
    console.log("[Inventory] 页面初始化开始");
    console.log(
        "[Inventory] Token 是否存在：",
        Boolean(localStorage.getItem("token"))
    );

    if (!localStorage.getItem("token")) {
        redirectToLogin();
        return;
    }

    bindEvents();

    // 两个请求相互独立，避免一个失败影响另一个。
    void loadUserProfile();
    void loadInventory();
}

if (document.readyState === "loading") {
    document.addEventListener(
        "DOMContentLoaded",
        initInventoryPage,
        { once: true }
    );
} else {
    initInventoryPage();
}