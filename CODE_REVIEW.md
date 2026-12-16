# FleaMarket 代码评审

> 目标：`~/cpp/FleaMarket`（gateway + AuthService + UserService + InventoryService，drogon + gRPC + RabbitMQ + PostgreSQL）
> 结论先说：**架构分层是对的，问题集中在「认证链路」和「响应契约」两处**——前者会导致线上安全与状态码错误，后者会让前端越写越乱。

---

## 一、致命问题（建议今天就改）

### P0-1 · 认证失败被吞，变成了 404

`util/JwtHandle.cc:16-32`

```cpp
int JwtHandler::getUserId(const std::string& token)
{
    try { ... return std::stoi(...); }
    catch (const std::exception& e) {
        std::cerr << "Token expired: " << e.what() << std::endl;
    }
    return -1;                 // ← 失败时返回 -1，不抛异常
}
```

而三个调用方都是这么写的：

```cpp
try { userId = JwtHandler::getUserId(token); }
catch (const std::exception& e) { /* → 401 */ }   // 永远不会走到
```

后果链：

1. token 过期/伪造 → `getUserId` 返回 `-1`
2. `userId` 声明是 `uint64_t` → **-1 变成 18446744073709551615**
3. 拿这个 ID 查库 → 查不到 → 返回 **404 "User not found"**
4. 前端 `js/inventory.js:82` 只在 **401** 时跳登录页 → 用户看到"用户不存在"，却不知道该重新登录

**改法**（两选一）：

```cpp
// A. 保持返回值风格：用 optional
std::optional<uint64_t> JwtHandler::getUserId(const std::string& token);

// B. 保持异常风格：catch 里 throw
catch (const std::exception& e) {
    throw std::runtime_error(std::string("invalid token: ") + e.what());
}
```

顺带：`int` 与 `uint64_t` 不一致，签名里就该用 `uint64_t`。

### P0-2 · Gateway 的 AuthFilter 是个空壳

`gateway/src/GatewayController.cc:3-13`

```cpp
void AuthFilter::doFilter(...)
{
    std::string token = req->getHeader("Authorization");
    if (token.empty()) token = req->getCookie("token");
    // 到此为止：既不调 fcb(拒绝)，也不调 fccb(放行)
}
```

drogon 的 filter 必须**二选一**调用 `fcb`（拦截）或 `fccb`（继续），否则请求永远挂着直到超时。

现在没出事，是因为它**根本没注册**——`ADD_METHOD_TO` 里没有 filter 参数。也就是说：**网关现在不做任何鉴权**，`/api/user/profile` 能不能访问完全靠下游服务自己校验。

正确写法：

```cpp
void AuthFilter::doFilter(const HttpRequestPtr& req, FilterCallback&& fcb, FilterChainCallback&& fccb)
{
    auto token = req->getHeader("Authorization");
    if (token.rfind("Bearer ", 0) == 0) token = token.substr(7);
    if (token.empty()) { auto r = HttpResponse::newHttpResponse(); r->setStatusCode(k401Unauthorized); fcb(r); return; }
    try { JwtHandler::getUserId(token); fccb(); }
    catch (...) { auto r = HttpResponse::newHttpResponse(); r->setStatusCode(k401Unauthorized); fcb(r); }
}
```

然后在路由上挂：

```cpp
ADD_METHOD_TO(UserController::getUserInfo, "/api/user/profile", Get, "AuthFilter");
```

建议：**网关做一次粗校验（token 能解析、未过期），业务服务做细校验（用户存在、有权限）**，不要让每个服务重复写一遍。

### P0-3 · 明文打印密码和 token

| 位置 | 代码 | 后果 |
|---|---|---|
| `AuthService/src/AuthController.cc:28` | `std::cout << "Received registration request: " << json->toStyledString()` | **注册密码明文进 stdout/日志文件** |
| `AuthService/src/AuthController.cc:88` | 同上（登录请求体） | 同上 |
| `AuthService/src/AuthController.cc:95` | `std::cout << "Token = " << token` | **token 进日志 = 拿到就能冒充用户** |
| `util/hash.cc:10` | `std::cout << "enter :" << ss.str()` | 每次算哈希都打印结果，**盐和密码哈希全泄露** |

对比一下：`UserController.cc:363` 反而写了注释「绝对不要记录明文密码」——说明你知道这条规则，只是 Auth 服务没做到。

日志里只该出现：**请求 id、用户名、结果枚举**，不该出现密码、token、盐、哈希。

### P0-4 · 数据库密码进了版本库，且没有 .gitignore

`config/config.json:13`

```json
"db_clients": [{ "user": "lunisolar", "passwd": "4164", ... }]
```

- 仓库**没有 `.gitignore`**，`git ls-files config` 显示四个 `config/*.json` 全部被跟踪
- 也就是说密码已经在 git 历史里（哪怕现在删文件也还在历史中）
- 更糟：这个 `4164` 和你的 SSH/系统密码是同一个

**改法**：

1. `config/` 加进 `.gitignore`，只提交 `config/*.json.example`
2. 密码走环境变量：drogon 支持 `${ENV}` 语法 —— `"passwd": "${DB_PASS}"`
3. 改掉这个密码（它已经进历史了）
4. 顺手把 `.cache/clangd/index/*.idx` 也 ignore 掉（现在 20 多个 idx 文件被跟踪，纯噪音）

### P0-5 · 密码哈希方式不安全

`util/hash.cc:57-61`

```cpp
std::string hashPasswordWithSalt(const std::string& password, const std::string& salt)
{
    return sha256(password + salt);     // 单次 SHA-256
}
```

单次 SHA-256 不是密码哈希函数：现代 GPU 每秒能算几十亿次，加盐只防彩虹表、不防暴破。

应该用 KDF：

- **推荐**：`libsodium` 的 `crypto_pwhash_str`（Argon2id），一行调用
- 或者 OpenSSL 的 `PKCS5_PBKDF2_HMAC`（>= 10 万轮）
- 或者 `bcrypt`（htpasswd 那套）

另外 `hash.cc:17` 的 `unsigned char salt[length];` 是**变长数组（VLA）**，C++ 标准里没有，GCC 靠扩展支持——换成 `std::vector<unsigned char> salt(length)`。

---

## 二、逻辑问题

### 2-1 · `/api/logout` 是 404

`gateway/include/GatewayController.h:50` 注册了 `logout`，转发到 `127.0.0.1:9001`；但 `AuthService` 只注册了 `/api/register` 和 `/api/login`（`AuthController.h:17-18`）。

→ 点退出登录实际返回 404。

要么实现：登出时把 token 加进 Redis 黑名单（`jti` + 过期时间），要么至少返回 200 并让前端清 localStorage（现在的做法是前端自己清，后端干脆不参与也行，但别转发到一个不存在的路由）。

### 2-2 · token 没有登出/失效机制

`AuthService.cc:116` 注释写着「根据用户id生成token,将其放入redis中」，但代码只 `generateToken`，**没有写 Redis**。

后果：token 泄露后 1 小时内无法作废；改密码后旧 token 依然有效。

建议：JWT 里加 `jti`，登录时存 Redis `jwt:{jti} = userId (TTL=1h)`，校验时查一次；登出删 key。或者干脆用不透明 session token + Redis 查表。

### 2-3 · 注册流程有三处隐患

`AuthService/src/AuthService.cc:53-96`

1. **TOCTOU 竞态**：先 `usernameExists` 再 `createUser`，并发下两个请求都能过检查。要靠数据库唯一约束兜底——`createUser` 返回 0 时应该区分「唯一键冲突」和「其他 DB 错误」，现在一律 `DatabaseError` → 前端 400，用户看到"Database error"。
2. **三个枚举是死代码**：`InvalidUsername` / `InvalidEmail` / `InvalidPassword` 定义了、也写了 message（`AuthService.cc:23-28`），但 `registerUser` 里**没有任何格式校验**，永远不会返回。要么补校验（用户名长度/字符集、邮箱正则、密码强度），要么删掉枚举。
3. **MQ 失败 = 数据不一致**：`publish` 返回 false 时只 `std::cout` 一句（`AuthService.cc:93`），用户已经创建但**仓库没初始化**。这种跨服务写入应该走 outbox 表（本地事务 + 定时重投），或者至少写入失败队列、支持对账补数。

### 2-4 · 登录暴露「用户名是否存在」

`AuthService.cc:103-113`：先查 `usernameExists` → 不存在返回 `UserNotFound`，密码错返回 `InvalidPassword`。

攻击者可以批量探测账号是否存在。**安全做法**：两种情况都返回同一个 `InvalidCredentials` + 同一条 message（"用户名或密码错误"），只在日志里区分。

另外登录做了**三次查询**（`usernameExists` → `verifyPassword` → `getUserIdByUsername`），可以一次 `SELECT id, password_hash, salt FROM users WHERE username=$1` 搞定。

### 2-5 · 其它零散问题

| 位置 | 问题 |
|---|---|
| `AuthController.cc:90-91` | 登录没有校验 `username`/`password` 是否为空（注册有，登录没有） |
| `AuthController.cc:20-27` | 错误响应是**纯文本** `resp->setBody("Invalid JSON")`，前端 `res.json()` 会抛异常 |
| `UserController.cc:160-172` | 更新资料要求传 `username`——但 username 是登录名，允许改会和 409 撞车；语义上应该只改 `nickname`/`email` |
| `InventoryService/src/InventoryController.cc:82-85` | `data["items"]` 建了两次，第一次被覆盖（空数组），实际没实现列表 |
| `InventoryController.cc:45` | 日志写 `"Invalid token in handleGetUserInfo"`——复制粘贴痕迹，这里是 inventory |
| `UserController.cc:11` / `InventoryController.cc:5` | `extractBearerToken` **两处重复定义**，应移到 `util/` |
| `main.cc`（三个服务） | 配置路径硬编码 `/home/lunisolar/cpp/FleaMarket/config/...`，换机器就跑不起来；用 `argv[1]` 或 `DSH_CONFIG` 环境变量 |
| `gateway/src/main.cc:8` | `std::cout << getDocumentRoot()` 只在启动时打印，属于调试残留 |
| `gateway_config.json:2-5` | 配置里有 `user_service.host/port`，但代码**完全没用**（全是硬编码 127.0.0.1:900x）——要么用起来，要么删掉 |
| 全局 | 日志混用 `std::cout` / `LOG_INFO` / `LOG_WARN` / `std::cerr`，级别和格式都不统一 |

---

## 三、HTTP 返回：这是最该改的地方

### 3-1 · 现状：三套格式并存

| 服务 | 成功 | 失败 | 错误响应体 |
|---|---|---|---|
| AuthService | `{"result":"success","message":"...","token":"..."}` | `{"result":"error","message":"..."}` | **纯文本**（`"Invalid JSON"`） |
| UserService | `{"success":true,"data":{...}}` | `{"success":false,"message":"..."}` | JSON |
| InventoryService | `{"success":true,"message":"...","data":{...}}` | `{"success":false,"message":"..."}` | JSON |
| Gateway | 透传上游 | 透传 | — |

前端因此写了两套判断：`login.html:570` 读 `data.result`，`js/inventory.js:130` 读 `json.success`。

**这就是「越写越乱」的起点**：每加一个服务，前端就多一种 if。

### 3-2 · 建议的统一契约

```jsonc
// 成功
{
  "code": 0,                      // 业务码，0 = 成功
  "message": "ok",
  "data": { ... },                // 没有数据时省略或 null
  "requestId": "01HX9..."         // 全链路追踪
}

// 失败
{
  "code": 1002,                   // 业务错误码，非 0
  "message": "用户名已存在",
  "data": null,
  "requestId": "01HX9..."
}
```

三个要点：

1. **`code` 用业务码，不用 HTTP 状态码兜底**——HTTP 状态码表达"哪一层出错"，业务码表达"具体错在哪"
2. **`message` 给用户看，`code` 给程序看**，不要靠 message 字符串做判断
3. **`requestId` 贯穿 gateway → service → DB 日志**，出问题能一条链路查下来

### 3-3 · 状态码对照表（现在错得最多的一列）

| 场景 | 现在 | 应该 |
|---|---|---|
| 参数缺失/格式错 | 400 | **400** ✓ |
| JSON 解析失败 | 400 + 纯文本 | **400** + JSON |
| 用户名/邮箱已存在 | 400 | **409 Conflict** |
| 密码错误 | 400 | **401 Unauthorized** |
| 未带 token / token 无效 | 401（实际走不到） | **401** + `WWW-Authenticate: Bearer` |
| 用户不存在 | 404 | **404**（但**别人查自己**时应 401） |
| 权限不足 | 无 | **403 Forbidden** |
| 数据库错误 | 400 | **500** |
| 下游服务不可用 | 无 | **502 / 503** |
| 请求体过大 | 无 | **413** |
| 限流 | 无 | **429** + `Retry-After` |

现在的实际现象：**注册失败（用户名重复）返回 400**——前端只能靠 message 判断，一旦做多语言就崩。

### 3-4 · 建议的业务码设计

```cpp
enum class ApiCode : int {
    Ok = 0,
    // 1xxx 通用
    BadRequest = 1001, InvalidJson = 1002, MissingField = 1003,
    Unauthorized = 1101, TokenExpired = 1102, TokenInvalid = 1103,
    Forbidden = 1201,
    NotFound = 1301,
    Conflict = 1401,
    // 2xxx 业务
    UsernameExists = 2001, EmailExists = 2002,
    WeakPassword = 2003,
    InventoryNotFound = 2101,
    // 5xxx 系统
    DbError = 5001, UpstreamError = 5002, Internal = 5003,
};
```

### 3-5 · 其它响应层建议

| 项 | 建议 |
|---|---|
| `Content-Type` | 所有 JSON 响应显式 `application/json; charset=utf-8`（drogon 的 `newHttpJsonResponse` 默认已带，纯文本错误分支要改） |
| 缓存 | 认证相关接口加 `Cache-Control: no-store`；静态资源反过来加长缓存 |
| 压缩 | 网关开 gzip（`app().enableGzip()`） |
| CORS | 如果前端以后独立部署，网关统一处理 `OPTIONS` 预检；现在同源可以先不做，但**别在每个服务里各写一份** |
| 版本 | 路由加 `/api/v1/...`。现在改格式还得同步改前端，有版本号就能新旧并存 |
| 分页 | `/api/inventory` 以后列表会变长：`?page=1&pageSize=20` → `{"items":[...],"total":N,"page":1,"pageSize":20}` |
| 幂等 | 注册/下单类 POST 支持 `Idempotency-Key` 头，避免重复提交 |
| 时间 | 统一 UTC + ISO8601（`2026-12-04T07:00:00Z`），不要混时间戳和字符串 |

### 3-6 · 最小改造路径（不动业务逻辑）

1. 在 `util/` 加一个 `ApiResponse` 工具（`ok(data)` / `fail(code,msg)`），三个服务都用它
2. 把 `AuthController` 三处纯文本错误换成 `fail(...)`
3. `AuthService::registerUser` 返回值里区分「已存在」→ controller 里映射 409
4. `getUserId` 修成抛异常 → 401 分支真正生效
5. 前端 `apiFetch` 统一读 `code === 0`

---

## 四、优先级清单

| 优先级 | 事项 | 预估 |
|---|---|---|
| P0 | `getUserId` 失败不抛异常（401 变 404） | 10 分钟 |
| P0 | 删掉明文密码/token/哈希的日志 | 10 分钟 |
| P0 | `config/` 加 `.gitignore`，密码改环境变量 | 20 分钟 |
| P0 | `AuthFilter` 空实现——要么写对要么删掉 | 20 分钟 |
| P1 | 密码哈希换 Argon2/PBKDF2 | 1 小时 |
| P1 | 统一响应契约（`code/message/data/requestId`） | 半天 |
| P1 | 状态码映射（409/401/500） | 半天 |
| P2 | token 失效机制（Redis jti / 黑名单） | 半天 |
| P2 | 注册的 outbox / 补偿 | 1 天 |
| P2 | 路由版本化 `/api/v1` | 2 小时 |

---

## 五、值得肯定的地方

- **分层清晰**：Controller 只管 HTTP，Service 管业务，Repository 管 SQL——比很多"一把梭"的写法强
- **UserController 的错误分类已经做对了**（401/404/409/500 都有，`UserController.cc:196-210`）
- **统一的 `extractBearerToken`**（虽然重复了两份，但逻辑是对的，且处理了 `Bearer ` 前缀截断）
- **前端 `apiFetch` 的设计不错**：统一注入 token、只在 401 时清凭证（`js/inventory.js:75-90`），注释也写清了「不在网络错误时清 token」这种容易踩的坑

把 Auth 服务的响应风格向 UserService 看齐，再修掉 P0 的几条，这个项目就相当能打了。
