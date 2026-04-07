# DeskDock 数据库设计方案

## 数据库技术选择

### 选择SQLite的理由
- **轻量级**：单个文件数据库，无需安装数据库服务器
- **零配置**：开箱即用，适合桌面应用程序
- **性能良好**：对于桌面应用的数据量完全足够
- **.NET生态完善**：Entity Framework Core提供优秀的ORM支持
- **跨平台**：支持Windows、macOS、Linux

### 技术栈
- **数据库**：SQLite 3.x
- **ORM框架**：Entity Framework Core 8.0
- **数据访问模式**：Repository模式 + Unit of Work模式
- **序列化**：JSON序列化用于复杂对象存储

## 数据库表结构设计

### 1. 容器表 (DockContainers)
存储用户创建的容器信息

| 字段名 | 类型 | 约束 | 说明 |
|--------|------|------|------|
| Id | GUID | PK, NOT NULL | 容器唯一标识 |
| Name | NVARCHAR(100) | NOT NULL | 容器名称 |
| Description | NVARCHAR(500) | NULL | 容器描述 |
| ContainerMode | INT | NOT NULL | 容器模式 (0:悬停, 1:吸附) |
| DockSide | INT | NULL | 吸附方向 (0:左,1:右,2:上,3:下) |
| PositionX | DOUBLE | NOT NULL | 容器X坐标 |
| PositionY | DOUBLE | NOT NULL | 容器Y坐标 |
| Width | DOUBLE | NOT NULL | 容器宽度 |
| Height | DOUBLE | NOT NULL | 容器高度 |
| ZIndex | INT | NOT NULL | 容器层级 |
| BackgroundColor | NVARCHAR(10) | NULL | 背景颜色 (#RRGGBBAA) |
| Opacity | DOUBLE | NOT NULL DEFAULT 1.0 | 透明度 (0.0-1.0) |
| IsVisible | BOOLEAN | NOT NULL DEFAULT 1 | 是否可见 |
| CreatedAt | DATETIME | NOT NULL | 创建时间 |
| UpdatedAt | DATETIME | NOT NULL | 更新时间 |

### 2. 应用启动项表 (LaunchItems)
存储应用程序启动信息，不创建真实快捷方式

| 字段名 | 类型 | 约束 | 说明 |
|--------|------|------|------|
| Id | GUID | PK, NOT NULL | 启动项唯一标识 |
| Name | NVARCHAR(100) | NOT NULL | 应用名称 |
| FilePath | NVARCHAR(500) | NOT NULL | 应用完整路径 |
| Arguments | NVARCHAR(500) | NULL | 启动参数 |
| WorkingDirectory | NVARCHAR(500) | NULL | 工作目录 |
| IconPath | NVARCHAR(500) | NULL | 图标路径 |
| IconData | BLOB | NULL | 图标数据 (Base64) |
| Description | NVARCHAR(500) | NULL | 应用描述 |
| Category | NVARCHAR(50) | NULL | 分类 |
| Tags | NVARCHAR(500) | NULL | 标签 (逗号分隔) |
| LaunchCount | INT | NOT NULL DEFAULT 0 | 启动次数 |
| LastLaunchedAt | DATETIME | NULL | 最后启动时间 |
| CreatedAt | DATETIME | NOT NULL | 创建时间 |
| UpdatedAt | DATETIME | NOT NULL | 更新时间 |

### 3. 容器内容关联表 (ContainerItems)
存储容器与启动项的关联关系

| 字段名 | 类型 | 约束 | 说明 |
|--------|------|------|------|
| Id | GUID | PK, NOT NULL | 关联关系ID |
| ContainerId | GUID | FK, NOT NULL | 容器ID |
| LaunchItemId | GUID | FK, NOT NULL | 启动项ID |
| DisplayOrder | INT | NOT NULL DEFAULT 0 | 显示顺序 |
| PositionX | DOUBLE | NULL | 在容器中的X坐标 |
| PositionY | DOUBLE | NULL | 在容器中的Y坐标 |
| CustomName | NVARCHAR(100) | NULL | 自定义名称 |
| CustomIcon | NVARCHAR(500) | NULL | 自定义图标 |
| IsPinned | BOOLEAN | NOT NULL DEFAULT 0 | 是否置顶 |
| CreatedAt | DATETIME | NOT NULL | 创建时间 |

### 4. 小组件表 (Widgets)
存储小组件配置信息

| 字段名 | 类型 | 约束 | 说明 |
|--------|------|------|------|
| Id | GUID | PK, NOT NULL | 小组件ID |
| WidgetType | NVARCHAR(50) | NOT NULL | 小组件类型 |
| Name | NVARCHAR(100) | NOT NULL | 小组件名称 |
| Configuration | TEXT | NULL | 配置信息 (JSON格式) |
| ContainerId | GUID | FK, NOT NULL | 所属容器ID |
| PositionX | DOUBLE | NULL | 在容器中的X坐标 |
| PositionY | DOUBLE | NULL | 在容器中的Y坐标 |
| Width | DOUBLE | NOT NULL | 宽度 |
| Height | DOUBLE | NOT NULL | 高度 |
| IsEnabled | BOOLEAN | NOT NULL DEFAULT 1 | 是否启用 |
| CreatedAt | DATETIME | NOT NULL | 创建时间 |
| UpdatedAt | DATETIME | NOT NULL | 更新时间 |

### 5. 用户设置表 (UserSettings)
存储用户全局设置

| 字段名 | 类型 | 约束 | 说明 |
|--------|------|------|------|
| Id | GUID | PK, NOT NULL | 设置ID |
| SettingKey | NVARCHAR(100) | UNIQUE, NOT NULL | 设置键 |
| SettingValue | TEXT | NOT NULL | 设置值 (JSON格式) |
| SettingType | NVARCHAR(50) | NOT NULL | 设置类型 |
| Category | NVARCHAR(50) | NOT NULL | 分类 |
| Description | NVARCHAR(500) | NULL | 描述 |
| CreatedAt | DATETIME | NOT NULL | 创建时间 |
| UpdatedAt | DATETIME | NOT NULL | 更新时间 |

### 6. 应用使用统计表 (UsageStatistics)
存储应用使用统计信息

| 字段名 | 类型 | 约束 | 说明 |
|--------|------|------|------|
| Id | GUID | PK, NOT NULL | 统计ID |
| ShortcutId | GUID | FK, NOT NULL | 快捷方式ID |
| LaunchDate | DATE | NOT NULL | 启动日期 |
| LaunchCount | INT | NOT NULL DEFAULT 0 | 当日启动次数 |
| TotalUsageTime | BIGINT | NOT NULL DEFAULT 0 | 总使用时间(秒) |
| LastLaunchedAt | DATETIME | NULL | 最后启动时间 |

## 实体类设计

### 1. 容器实体 (DockContainer)
```csharp
public class DockContainer
{
    public Guid Id { get; set; }
    public string Name { get; set; } = string.Empty;
    public string? Description { get; set; }
    public ContainerMode Mode { get; set; }
    public DockSide? DockSide { get; set; }
    public double PositionX { get; set; }
    public double PositionY { get; set; }
    public double Width { get; set; }
    public double Height { get; set; }
    public int ZIndex { get; set; }
    public string? BackgroundColor { get; set; }
    public double Opacity { get; set; } = 1.0;
    public bool IsVisible { get; set; } = true;
    public DateTime CreatedAt { get; set; }
    public DateTime UpdatedAt { get; set; }
    
    // 导航属性
    public virtual ICollection<ContainerItem> ContainerItems { get; set; } = new List<ContainerItem>();
    public virtual ICollection<Widget> Widgets { get; set; } = new List<Widget>();
}

public enum ContainerMode
{
    Hover = 0,      // 悬停模式
    Dock = 1        // 吸附收起模式
}

public enum DockSide
{
    Left = 0,
    Right = 1,
    Top = 2,
    Bottom = 3
}
```

### 2. 启动项实体 (LaunchItem)
```csharp
public class LaunchItem
{
    public Guid Id { get; set; }
    public string Name { get; set; } = string.Empty;
    public string FilePath { get; set; } = string.Empty;
    public string? Arguments { get; set; }
    public string? WorkingDirectory { get; set; }
    public string? IconPath { get; set; }
    public byte[]? IconData { get; set; }
    public string? Description { get; set; }
    public string? Category { get; set; }
    public string? Tags { get; set; }
    public int LaunchCount { get; set; }
    public DateTime? LastLaunchedAt { get; set; }
    public DateTime CreatedAt { get; set; }
    public DateTime UpdatedAt { get; set; }
    
    // 导航属性
    public virtual ICollection<ContainerItem> ContainerItems { get; set; } = new List<ContainerItem>();
    public virtual ICollection<UsageStatistic> UsageStatistics { get; set; } = new List<UsageStatistic>();
}
```

### 3. 容器内容关联实体 (ContainerItem)
```csharp
public class ContainerItem
{
    public Guid Id { get; set; }
    public Guid ContainerId { get; set; }
    public Guid LaunchItemId { get; set; }
    public int DisplayOrder { get; set; }
    public double? PositionX { get; set; }
    public double? PositionY { get; set; }
    public string? CustomName { get; set; }
    public string? CustomIcon { get; set; }
    public bool IsPinned { get; set; }
    public DateTime CreatedAt { get; set; }
    
    // 导航属性
    public virtual DockContainer Container { get; set; } = null!;
    public virtual LaunchItem LaunchItem { get; set; } = null!;
}
```

## 数据库上下文设计

### AppDbContext
```csharp
public class AppDbContext : DbContext
{
    public DbSet<DockContainer> DockContainers { get; set; }
    public DbSet<LaunchItem> LaunchItems { get; set; }
    public DbSet<ContainerItem> ContainerItems { get; set; }
    public DbSet<Widget> Widgets { get; set; }
    public DbSet<UserSetting> UserSettings { get; set; }
    public DbSet<UsageStatistic> UsageStatistics { get; set; }
    
    protected override void OnConfiguring(DbContextOptionsBuilder optionsBuilder)
    {
        // SQLite连接字符串
        string dbPath = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
            "DeskDock",
            "deskdock.db");
        
        // 确保目录存在
        Directory.CreateDirectory(Path.GetDirectoryName(dbPath)!);
        
        optionsBuilder.UseSqlite($"Data Source={dbPath}");
    }
    
    protected override void OnModelCreating(ModelBuilder modelBuilder)
    {
        // 配置实体关系
        modelBuilder.Entity<ContainerItem>()
            .HasOne(ci => ci.Container)
            .WithMany(c => c.ContainerItems)
            .HasForeignKey(ci => ci.ContainerId)
            .OnDelete(DeleteBehavior.Cascade);
            
        modelBuilder.Entity<ContainerItem>()
            .HasOne(ci => ci.LaunchItem)
            .WithMany(li => li.ContainerItems)
            .HasForeignKey(ci => ci.LaunchItemId)
            .OnDelete(DeleteBehavior.Cascade);
            
        // 配置索引
        modelBuilder.Entity<DockContainer>()
            .HasIndex(c => c.ZIndex);
            
        modelBuilder.Entity<LaunchItem>()
            .HasIndex(li => li.Category);
            
        modelBuilder.Entity<UsageStatistic>()
            .HasIndex(us => us.LaunchDate);
    }
}
```

## 数据访问层架构

### Repository模式实现
```csharp
public interface IRepository<T> where T : class
{
    Task<T?> GetByIdAsync(Guid id);
    Task<IEnumerable<T>> GetAllAsync();
    Task AddAsync(T entity);
    Task UpdateAsync(T entity);
    Task DeleteAsync(Guid id);
    Task<bool> ExistsAsync(Guid id);
}

public class Repository<T> : IRepository<T> where T : class
{
    private readonly AppDbContext _context;
    private readonly DbSet<T> _dbSet;
    
    public Repository(AppDbContext context)
    {
        _context = context;
        _dbSet = context.Set<T>();
    }
    
    public async Task<T?> GetByIdAsync(Guid id)
    {
        return await _dbSet.FindAsync(id);
    }
    
    // 其他方法实现...
}
```

### Unit of Work模式
```csharp
public interface IUnitOfWork : IDisposable
{
    IDockContainerRepository DockContainers { get; }
    IShortcutRepository Shortcuts { get; }
    IContainerItemRepository ContainerItems { get; }
    Task<int> SaveChangesAsync();
}

public class UnitOfWork : IUnitOfWork
{
    private readonly AppDbContext _context;
    
    public UnitOfWork(AppDbContext context)
    {
        _context = context;
        DockContainers = new DockContainerRepository(context);
        Shortcuts = new ShortcutRepository(context);
        ContainerItems = new ContainerItemRepository(context);
    }
    
    public IDockContainerRepository DockContainers { get; }
    public IShortcutRepository Shortcuts { get; }
    public IContainerItemRepository ContainerItems { get; }
    
    public async Task<int> SaveChangesAsync()
    {
        return await _context.SaveChangesAsync();
    }
    
    public void Dispose()
    {
        _context.Dispose();
    }
}
```

## 数据迁移和初始化

### 数据库迁移
```bash
# 创建迁移
dotnet ef migrations add InitialCreate

# 应用迁移
dotnet ef database update
```

### 数据初始化
```csharp
public class DatabaseInitializer
{
    public static async Task InitializeAsync(AppDbContext context)
    {
        // 确保数据库已创建
        await context.Database.EnsureCreatedAsync();
        
        // 初始化默认数据
        if (!context.DockContainers.Any())
        {
            var defaultContainer = new DockContainer
            {
                Id = Guid.NewGuid(),
                Name = "默认容器",
                Mode = ContainerMode.Hover,
                PositionX = 100,
                PositionY = 100,
                Width = 300,
                Height = 200,
                ZIndex = 1,
                BackgroundColor = "#1AFFFFFF",
                Opacity = 0.9,
                CreatedAt = DateTime.Now,
                UpdatedAt = DateTime.Now
            };
            
            context.DockContainers.Add(defaultContainer);
            await context.SaveChangesAsync();
        }
    }
}
```

## 性能优化考虑

### 1. 索引优化
- 为常用查询字段创建索引
- 避免过度索引影响写入性能

### 2. 查询优化
- 使用Include进行关联查询
- 分页查询大数据集
- 避免N+1查询问题

### 3. 缓存策略
- 使用内存缓存存储常用数据
- 实现缓存失效机制

### 4. 连接管理
- 使用连接池
- 及时释放数据库连接

## 备份和恢复

### 自动备份
```csharp
public class DatabaseBackupService
{
    public async Task BackupAsync(string backupPath)
    {
        string dbPath = GetDatabasePath();
        File.Copy(dbPath, backupPath, true);
    }
    
    public async Task RestoreAsync(string backupPath)
    {
        string dbPath = GetDatabasePath();
        File.Copy(backupPath, dbPath, true);
    }
}
```

这个数据库设计方案为EdgeDock提供了完整的数据存储解决方案，支持容器管理、快捷方式管理、用户设置等核心功能。

---

*本文档将持续更新，记录数据库设计和实现细节。*
