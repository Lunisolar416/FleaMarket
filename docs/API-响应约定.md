# API 响应约定

> 所有 HTTP 接口（网关 `:8080` 对前端）都按这份约定返回。
> 后端的四个服务（Auth/User/Inventory/…）是内部服务，可以有自己的格式，但**出了网关就必须是这份**。

---

## 一、统一信封

```json
{
  "code": 0,
  "message": "ok",
  "success": true,
  "data": { }
}
```

| 字段 | 类型 | 说明 |
|---|---|---|
| `code` | int | 0 = 业务成功；非 0 = 业务错误码（见第五节） |
| `message` | string | 给人看的一句话，中文，不超过 200 字 |
| `success` | bool | 等价于 `code == 0`，前端主要用这个判断 |
| `data` | object / null | **业务数据本身**，见第二节 |

### data 里放什么，不放什么

- ✅ 放：业务对象、列表容器、操作结果
- ❌ 不放：`code` / `message` / `success`（信封已经有了，再放就是 `data.data`）
- ❌ 不要二次套壳

```jsonc
// 对
{ "success": true, "data": { "nickname": "lunisolar", "level": 1 } }

// 错（前端得写 json.data.data.nickname）
{ "success": true, "data": { "success": true, "data": { "nickname": "lunisolar" } } }
```

> **这条是踩过的坑**：网关曾经为了"统一格式"把各服务原始 body 整个塞进 `data`，而 UserService 本来就返回 `{success,data}`，结果前端 `json.data.nickname` 全是 `undefined`。
> 网关的正确做法：上游本身已经是信封的，**展开内层**；不是的，才用整个 body 当 `data`。

---

## 二、三种成功形态

### 1. 返回单个对象

```json
{
  "code": 0, "message": "ok", "success": true,
  "data": {
    "userId": 15,
    "nickname": "lunisolar",
    "roubles": 1,
    "createdAt": "2026-12-04T07:30:00Z"
  }
}
```

### 2. 返回列表（**永远不要裸数组**）

```json
{
  "code": 0, "message": "ok", "success": true,
  "data": {
    "items": [ { }, { } ],
    "total": 128,
    "page": 1,
    "pageSize": 20
  }
}
```

- 不分页的短列表也保持 `{ "items": [...] }`，以后加分页不用改前端结构
- 空列表是 `"items": []` + `success: true`，**不是错误**（空仓库不是失败）

### 3. 无返回数据（删除 / 退出登录）

```json
{ "code": 0, "message": "已删除", "success": true, "data": null }
```

---

## 三、失败响应

```json
{
  "code": 2001,
  "message": "登录已过期，请重新登录",
  "success": false,
  "data": null
}
```

写出错细节时（可选）：

```json
{
  "code": 1001,
  "message": "用户名长度不合法",
  "success": false,
  "data": { "field": "username", "reason": "长度需在 3-20 之间" }
}
```

规则：

- `success: false` 时 `data` 允许为 `null`，也可以是 `{field, reason}` 之类的结构化提示
- `message` 是**给人看的**，不要塞堆栈、SQL、内部服务名
- 不要把异常原文直接吐给前端（安全 + 体验），日志里记全，响应里只说人话

---

## 四、HTTP 状态码

| HTTP | 什么时候 | `success` |
|---|---|---|
| 200 | 业务成功 | true |
| 201 | 创建成功（注册、下单） | true |
| 400 | 参数错误 / JSON 解析失败 | false |
| 401 | 未登录 / token 无效或过期 | false |
| 403 | 已登录但没权限 | false |
| 404 | 资源不存在 | false |
| 409 | 冲突（用户名已存在、库存不足） | false |
| 429 | 限流 | false |
| 500 | 服务内部错误 | false |
| 503 | 依赖服务不可用（数据库/消息队列挂了） | false |

要点：

- **401 必须触发前端跳登录页**，所以 401 要准：token 缺失/过期/签名错 → 401，不要用 200 + code 糊弄
- 业务失败不要一律 200：搜索无结果 = 200；查一个不存在的用户 = 404

---

## 五、错误码分段

`code` 用 4 位，按来源分段，方便一眼看出是谁报的：

| 区间 | 含义 | 例 |
|---|---|---|
| 0 | 成功 | — |
| 1xxx | 参数/校验 | 1001 参数缺失、1002 格式错误、1003 越界 |
| 2xxx | 认证/权限 | 2001 未登录、2002 token 过期、2003 无权限 |
| 3xxx | 资源/业务规则 | 3001 用户不存在、3002 用户名已占用、3003 余额不足、3004 库存不足 |
| 4xxx | 下游服务 | 4001 数据库错误、4002 消息队列不可用 |
| 5xxx | 网关自身 | 5001 路由不存在、5002 上游响应非 JSON |

新增码随手在这张表里补一行。

---

## 六、字段约定

| 类别 | 约定 | 例 |
|---|---|---|
| 字段命名 | 小驼峰 `camelCase` | `userId`、`createdAt` |
| 主键 | `id`（业务对象自身），关联用 `xxxId` | `id`、`userId`、`itemId` |
| 时间 | ISO 8601 UTC，带 `Z` | `"2026-12-04T07:30:00Z"` |
| 金额/货币 | **整数**，最小单位（卢布就是卢布，分就存分） | `"roubles": 1500` |
| 枚举 | 小写下划线字符串 | `"status": "in_progress"` |
| 布尔 | `true/false`，字段名用 `isXxx`/`hasXxx` | `"isOpen": true` |
| 空值 | 用 `null`，不要用 `""` 或 `-1` 表示"没有" | `"avatarUrl": null` |
| 浮点 | 避免；必须用时固定精度 | 价格别用 float |

---

## 七、网关的职责边界

网关只做四件事，不做业务：

1. **鉴权**：校验 JWT，把 `userId` 透传给下游（下游不再自己解 token）
2. **结构化信封**：上游是信封 → 展开 `data`；上游不是 → 整个 body 当 `data`
3. **业务字段平铺**：顶层同时铺 `data` 里的字段（兼容读 `json.nickname` 的老代码）
4. **错误归一**：下游超时/连不上 → `503 + code 4002`，不要 500 也不要穿透

```cpp
// 统一出口，所有分支都走它
Json::Value ok(const Json::Value& data, const std::string& msg = "ok");
void fail(HttpResponsePtr resp, int httpStatus, int code, const std::string& msg,
          const Json::Value& extra = Json::Value());
```

---

## 八、前端怎么读

```js
async function api(path, opts = {}) {
  const res = await fetch(path, {
    ...opts,
    headers: {
      "Content-Type": "application/json",
      ...(localStorage.getItem("token")
        ? { Authorization: "Bearer " + localStorage.getItem("token") }
        : {}),
      ...opts.headers,
    },
  });

  if (res.status === 401) { location.href = "/login.html"; throw new Error("未登录"); }

  const json = await res.json().catch(() => ({}));
  if (!res.ok || json.success === false) {
    throw new Error(json.message || `请求失败（${res.status}）`);
  }
  return json.data;          // ← 只拿 data，别摸信封
}
```

调用方：

```js
const user = await api("/api/user/profile");
nicknameEl.textContent = user.nickname;
```

---

## 九、写新接口前的自测清单

```bash
TOKEN=$(curl -s -X POST localhost:8080/api/login -H 'Content-Type: application/json' \
  -d '{"username":"x","password":"y"}' | python3 -c 'import sys,json;print((json.load(sys.stdin).get("data") or {}).get("token",""))')

# 1) 成功
curl -s -H "Authorization: Bearer $TOKEN" localhost:8080/api/<你的接口>
#   ✅ success=true  ✅ data 里直接是业务字段  ✅ 没有 data.data

# 2) 无 token
curl -s -i localhost:8080/api/<你的接口> | head -1
#   ✅ HTTP 401  ✅ success=false  ✅ code 2xxx

# 3) 参数错
curl -s -X POST localhost:8080/api/<你的接口> -H 'Content-Type: application/json' -d '{}'
#   ✅ HTTP 400  ✅ message 说清楚缺什么

# 4) 下游服务挂掉（kill 一个下游再测）
#   ✅ HTTP 503  ✅ code 4xxx  ✅ message 不含堆栈
```

四条都过，就不用再回来问格式。
