using System;
using System.Collections.ObjectModel;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Controls;
using System.ComponentModel;
using WinForms = System.Windows.Forms;

namespace ObservatoryUI
{
    public class CosmicItemVM
    {
        public string Type { get; set; } = "";
        public string Name { get; set; } = "";
        public float Mass { get; set; }
        public string SpecificCalc { get; set; } = "";
        public IntPtr NativePtr { get; set; }
    }

    public partial class MainWindow : Window
    {
        private const string DllName = "ObservatoryCore.dll";

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        private static extern IntPtr CreateStar(string name, float mass, float x, float y, float z, double speed, float radius, float lightPower, int age);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr GetStarInfo(IntPtr obj);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern double GetStarLifetime(IntPtr obj);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        private static extern IntPtr GetStarSpectralClass(IntPtr obj);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern float GetStarSchwarzschild(IntPtr obj);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool SaveStarToFile(IntPtr obj, string filename);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern void DeleteStar(IntPtr obj);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        private static extern IntPtr CreatePlanet(string name, float mass, float x, float y, float z, double speed, float radius, int dist, [MarshalAs(UnmanagedType.I1)] bool hasAtm, int sat, int spin);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr GetPlanetInfo(IntPtr obj);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern double GetPlanetGravity(IntPtr obj);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool SavePlanetToFile(IntPtr obj, string filename);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern void DeletePlanet(IntPtr obj);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        private static extern IntPtr CreateBlackhole(string name, float mass, float x, float y, float z, double speed, float horizonRadius, double spin, float charge);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr GetBlackholeInfo(IntPtr obj);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern float GetBlackholeSchwarzschild(IntPtr obj);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern double GetBlackholeEnergy(IntPtr obj);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool SaveBlackholeToFile(IntPtr obj, string filename);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern void DeleteBlackholes(IntPtr obj);

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void GenericObjectLoadedCallback(IntPtr objPtr, [MarshalAs(UnmanagedType.LPStr)] string name, int type);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        private static extern void LoadAllObjectsUnified(string filepath, GenericObjectLoadedCallback callback);
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool DeleteObjectFromDatabase(string filepath, string name);

        public ObservableCollection<CosmicItemVM> Items { get; set; } = new();
        private WinForms.NotifyIcon _notifyIcon;
        private WinForms.ContextMenuStrip _trayMenu;
        private bool _isExiting;

        public MainWindow()
        {
            InitializeComponent();
            ObjectsListView.ItemsSource = Items;

            LoadSavedObjects();
            UpdateCount();

            _trayMenu = new WinForms.ContextMenuStrip();
            _trayMenu.Items.Add("Відкрити ORBITA", null, (_, _) => ShowFromTray());
            _trayMenu.Items.Add(new WinForms.ToolStripSeparator());
            _trayMenu.Items.Add("Вийти", null, (_, _) => ExitFromTray());

            _notifyIcon = new WinForms.NotifyIcon
            {
                Icon = System.Drawing.SystemIcons.Application,
                Visible = true,
                Text = "ORBITA Observatory",
                ContextMenuStrip = _trayMenu
            };
            _notifyIcon.MouseClick += NotifyIcon_MouseClick;
            this.StateChanged += MainWindow_StateChanged;
            this.Closing += MainWindow_Closing;
        }

        private void NotifyIcon_MouseClick(object sender, WinForms.MouseEventArgs e)
        {
            if (e.Button == WinForms.MouseButtons.Left)
                ShowFromTray();
        }

        private void MainWindow_StateChanged(object sender, EventArgs e)
        {
            if (WindowState == WindowState.Minimized)
                Hide();
        }

        private void MainWindow_Closing(object sender, CancelEventArgs e)
        {
            // The window's close button minimizes the application to the tray.
            // The tray menu is the explicit way to terminate the process.
            if (!_isExiting)
            {
                e.Cancel = true;
                Hide();
            }
        }

        private void ShowFromTray()
        {
            Show();
            WindowState = WindowState.Normal;
            Activate();
        }

        private void ExitFromTray()
        {
            _isExiting = true;
            Close();
        }

        private void LoadSavedObjects()
        {
            string dbDir = "Database";
            string filePath = Path.Combine(dbDir, "observatory_data.bin");

            if (!File.Exists(filePath)) return;

            try
            {
                LoadAllObjectsUnified(filePath, (ptr, name, type) =>
                {
                    if (type == 1) // Star
                    {
                        string info = Marshal.PtrToStringAnsi(GetStarInfo(ptr)) ?? "";
                        Items.Add(new CosmicItemVM
                        {
                            Type = "Star",
                            Name = name,
                            Mass = ReadMass(info),
                            SpecificCalc = BuildSpecificCalc("Star", ptr),
                            NativePtr = ptr
                        });
                    }
                    else if (type == 2) // Planet
                    {
                        string info = Marshal.PtrToStringAnsi(GetPlanetInfo(ptr)) ?? "";
                        Items.Add(new CosmicItemVM
                        {
                            Type = "Planet",
                            Name = name,
                            Mass = ReadMass(info),
                            SpecificCalc = BuildSpecificCalc("Planet", ptr),
                            NativePtr = ptr
                        });
                    }
                    else if (type == 3) // Blackhole
                    {
                        string info = Marshal.PtrToStringAnsi(GetBlackholeInfo(ptr)) ?? "";
                        Items.Add(new CosmicItemVM
                        {
                            Type = "Blackhole",
                            Name = name,
                            Mass = ReadMass(info),
                            SpecificCalc = BuildSpecificCalc("Blackhole", ptr),
                            NativePtr = ptr
                        });
                    }
                });
                UpdateCount();
            }
            catch (Exception ex)
            {
                MessageBox.Show("Помилка завантаження бази: " + ex.Message, "Помилка", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        protected override void OnClosed(EventArgs e)
        {
            foreach (var item in Items.ToArray()) ReleaseNativeObject(item);
            _notifyIcon.MouseClick -= NotifyIcon_MouseClick;
            _notifyIcon.Dispose();
            _trayMenu.Dispose();
            base.OnClosed(e);
        }

        private void OpenAddModal_Click(object sender, RoutedEventArgs e)
        {
            AddObjectWindow addWin = new AddObjectWindow();
            if (addWin.ShowDialog() == true)
            {
                // ПЕРЕВІРКА НА ДУБЛІКАТ ВИКОНУЄТЬСЯ ДО СТВОРЕННЯ ОБ'ЄКТА
                string trimmedName = addWin.ObjName.Trim();
                if (Items.Any(i => i.Name.Equals(trimmedName, StringComparison.OrdinalIgnoreCase)))
                {
                    MessageBox.Show($"Об'єкт із назвою '{trimmedName}' вже існує в каталозі!", "Помилка дублювання", MessageBoxButton.OK, MessageBoxImage.Warning);
                    return;
                }

                try
                {
                    ValidateInput(addWin);
                    IntPtr ptr = IntPtr.Zero;
                    string specResult = "";

                    if (addWin.SelectedType == "Star")
                    {
                        ptr = CreateStar(trimmedName, addWin.ObjMass, addWin.X, addWin.Y, addWin.Z, addWin.Speed, addWin.Val1, addWin.Val2, (int)addWin.Val3);
                        specResult = BuildSpecificCalc("Star", ptr);
                    }
                    else if (addWin.SelectedType == "Planet")
                    {
                        ptr = CreatePlanet(trimmedName, addWin.ObjMass, addWin.X, addWin.Y, addWin.Z, addWin.Speed, addWin.Val1, addWin.DistanceFromStar, addWin.HasAtmosphere, (int)addWin.Val3, addWin.SpinSpeed);
                        specResult = BuildSpecificCalc("Planet", ptr);
                    }
                    else if (addWin.SelectedType == "Blackhole")
                    {
                        ptr = CreateBlackhole(trimmedName, addWin.ObjMass, addWin.X, addWin.Y, addWin.Z, addWin.Speed, addWin.Val1, addWin.Spin, addWin.Val3);
                        specResult = BuildSpecificCalc("Blackhole", ptr);
                    }

                    if (ptr != IntPtr.Zero)
                    {
                        Items.Add(new CosmicItemVM
                        {
                            Type = addWin.SelectedType,
                            Name = trimmedName,
                            Mass = addWin.ObjMass,
                            SpecificCalc = specResult,
                            NativePtr = ptr
                        });
                        UpdateCount();
                    }
                }
                catch (Exception ex)
                {
                    MessageBox.Show("Помилка створення (можливо, невалідні або від'ємні значення): " + ex.Message, "Помилка валідації", MessageBoxButton.OK, MessageBoxImage.Error);
                }
            }
        }

        private void ObjectsListView_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (ObjectsListView.SelectedItem is not CosmicItemVM item || item.NativePtr == IntPtr.Zero) return;

            string info = item.Type switch
            {
                "Star" => Marshal.PtrToStringAnsi(GetStarInfo(item.NativePtr)) ?? "",
                "Planet" => Marshal.PtrToStringAnsi(GetPlanetInfo(item.NativePtr)) ?? "",
                "Blackhole" => Marshal.PtrToStringAnsi(GetBlackholeInfo(item.NativePtr)) ?? "",
                _ => ""
            };

            DetailNameText.Text = item.Name;
            DetailTypeText.Text = $"Тип об'єкта: {item.Type} | Маса: {item.Mass}";
            DetailInfoBox.Text = FormatObjectInfo(info);
            DetailMethodBox.Text = item.SpecificCalc;
        }

        private void SaveSingle_Click(object sender, RoutedEventArgs e)
        {
            if (ObjectsListView.SelectedItem is CosmicItemVM item)
            {
                if (item.NativePtr == IntPtr.Zero)
                {
                    MessageBox.Show("Помилка: Недійсний вказівник об'єкта!", "Помилка", MessageBoxButton.OK, MessageBoxImage.Error);
                    return;
                }

                try
                {
                    Directory.CreateDirectory("Database");
                    string filePath = "Database/observatory_data.bin";

                    // Перевіряємо через функцію C++, чи є вже такий об'єкт у файлі
                    bool saved = false;
                    if (item.Type == "Star")
                    {
                        saved = SaveStarToFile(item.NativePtr, filePath);
                    }
                    else if (item.Type == "Planet")
                    {
                        saved = SavePlanetToFile(item.NativePtr, filePath);
                    }
                    else if (item.Type == "Blackhole")
                    {
                        saved = SaveBlackholeToFile(item.NativePtr, filePath);
                    }

                    MessageBox.Show(saved
                        ? $"Об'єкт '{item.Name}' успішно збережено в базу даних."
                        : $"Об'єкт '{item.Name}' вже є в базі або файл бази недоступний.",
                        saved ? "Збереження" : "Не збережено", MessageBoxButton.OK,
                        saved ? MessageBoxImage.Information : MessageBoxImage.Warning);
                }
                catch (Exception ex)
                {
                    MessageBox.Show("Сталася помилка при збереженні: " + ex.Message, "Помилка", MessageBoxButton.OK, MessageBoxImage.Error);
                }
            }
            else
            {
                MessageBox.Show("Оберіть об'єкт із таблиці!");
            }
        }

        private void EditObject_Click(object sender, RoutedEventArgs e)
        {
            if (ObjectsListView.SelectedItem is CosmicItemVM item)
            {
                AddObjectWindow editWin = new AddObjectWindow(item.Name, item.Mass, item.Type);
                if (editWin.ShowDialog() == true)
                {
                    try
                    {
                        ValidateInput(editWin);
                        string editedName = editWin.ObjName.Trim();
                        if (Items.Any(i => !ReferenceEquals(i, item) && i.Name.Equals(editedName, StringComparison.OrdinalIgnoreCase)))
                            throw new ArgumentException($"Об'єкт із назвою '{editedName}' вже є в каталозі.");

                    IntPtr newPtr = IntPtr.Zero;

                    if (item.Type == "Star")
                    {
                        newPtr = CreateStar(editedName, editWin.ObjMass, editWin.X, editWin.Y, editWin.Z, editWin.Speed, editWin.Val1, editWin.Val2, (int)editWin.Val3);
                    }
                    else if (item.Type == "Planet")
                    {
                        newPtr = CreatePlanet(editedName, editWin.ObjMass, editWin.X, editWin.Y, editWin.Z, editWin.Speed,
                            editWin.Val1, 150, editWin.HasAtmosphere, (int)editWin.Val3, editWin.SpinSpeed);
                    }
                    else if (item.Type == "Blackhole")
                    {
                        newPtr = CreateBlackhole(editedName, editWin.ObjMass, editWin.X, editWin.Y, editWin.Z, editWin.Speed, editWin.Val1, editWin.Spin, editWin.Val3);
                    }

                    if (newPtr == IntPtr.Zero) throw new InvalidOperationException("Не вдалося створити об'єкт.");
                    string specResult = BuildSpecificCalc(item.Type, newPtr);
                    ReleaseNativeObject(item);

                    item.Name = editWin.ObjName;
                    item.Mass = editWin.ObjMass;
                    item.NativePtr = newPtr;
                    item.SpecificCalc = specResult;

                    ObjectsListView.Items.Refresh();
                    ObjectsListView_SelectionChanged(sender, null!);
                    MessageBox.Show("Параметри об'єкта успішно оновлено!", "Редагування", MessageBoxButton.OK, MessageBoxImage.Information);
                    }
                    catch (Exception ex)
                    {
                        MessageBox.Show("Не вдалося оновити об'єкт: " + ex.Message, "Помилка валідації", MessageBoxButton.OK, MessageBoxImage.Error);
                    }
                }
            }
            else
            {
                MessageBox.Show("Оберіть об'єкт для редагування!");
            }
        }

        private void DeleteObject_Click(object sender, RoutedEventArgs e)
        {
            if (ObjectsListView.SelectedItem is CosmicItemVM item)
            {
                bool deletedFromDatabase = false;
                try
                {
                    deletedFromDatabase = DeleteObjectFromDatabase("Database/observatory_data.bin", item.Name);
                }
                catch (Exception ex)
                {
                    MessageBox.Show("Не вдалося оновити файл бази: " + ex.Message, "Помилка бази", MessageBoxButton.OK, MessageBoxImage.Error);
                }
                ReleaseNativeObject(item);

                Items.Remove(item);
                UpdateCount();
                DetailNameText.Text = "Оберіть запис";
                DetailTypeText.Text = "Тип: -";
                DetailInfoBox.Clear();
                DetailMethodBox.Clear();
                MessageBox.Show(deletedFromDatabase
                    ? "Об'єкт видалено з пам'яті та бази даних."
                    : "Об'єкт видалено з пам'яті. Запису з такою назвою в базі не було.",
                    "Видалення", MessageBoxButton.OK, MessageBoxImage.Information);
            }
        }

        private void UpdateCount() => TotalCountText.Text = Items.Count.ToString("D2");

        private static string BuildSpecificCalc(string type, IntPtr ptr)
        {
            return type switch
            {
                "Star" => $"Спектральний клас: {Marshal.PtrToStringAnsi(GetStarSpectralClass(ptr)) ?? "Невідомий"}\n" +
                          $"Тривалість життя: {GetStarLifetime(ptr):E3} років\n" +
                          $"Радіус Шварцшильда: {GetStarSchwarzschild(ptr):F2} км",
                "Planet" => $"Прискорення вільного падіння: {GetPlanetGravity(ptr):E3} м/с²",
                "Blackhole" => $"Радіус Шварцшильда: {GetBlackholeSchwarzschild(ptr):F2} км\n" +
                               $"Енергія акреційного диска: {GetBlackholeEnergy(ptr):E3}",
                _ => "Немає обчислень для цього типу об'єкта."
            };
        }

        private static float ReadMass(string info)
        {
            string massLine = info.Split('\n').FirstOrDefault(line => line.StartsWith("Maca", StringComparison.Ordinal));
            return massLine != null && float.TryParse(massLine.Substring(4), NumberStyles.Float,
                CultureInfo.InvariantCulture, out float mass) ? mass : 0;
        }

        private static string FormatObjectInfo(string info)
        {
            string[] fields =
            {
                "_HasAtmosfere", "DistanceFromStar", "SatelLitesCount", "EvenHorizonRadius",
                "_LightPower", "_Age", "SpinSpeed", "Name", "Maca", "Radius", "Speed", "Spin", "Charge", "X", "Y", "Z"
            };
            return string.Join(Environment.NewLine, info.Split('\n', StringSplitOptions.RemoveEmptyEntries).Select(line =>
            {
                string field = fields.FirstOrDefault(candidate => line.StartsWith(candidate, StringComparison.Ordinal));
                if (field == null) return line.Trim();
                string label = field switch
                {
                    "Name" => "Назва",
                    "Maca" => "Маса",
                    "X" => "Координата X",
                    "Y" => "Координата Y",
                    "Z" => "Координата Z",
                    "Speed" => "Швидкість",
                    "Radius" => "Радіус",
                    "_LightPower" => "Світність",
                    "_Age" => "Вік",
                    "DistanceFromStar" => "Відстань до зорі",
                    "_HasAtmosfere" => "Атмосфера",
                    "SatelLitesCount" => "Кількість супутників",
                    "SpinSpeed" => "Швидкість обертання",
                    "EvenHorizonRadius" => "Радіус горизонту подій",
                    "Spin" => "Спін",
                    "Charge" => "Заряд",
                    _ => field
                };
                return $"{label}: {line.Substring(field.Length).Trim()}";
            }));
        }

        private static void ReleaseNativeObject(CosmicItemVM item)
        {
            if (item.NativePtr == IntPtr.Zero) return;
            if (item.Type == "Star") DeleteStar(item.NativePtr);
            else if (item.Type == "Planet") DeletePlanet(item.NativePtr);
            else if (item.Type == "Blackhole") DeleteBlackholes(item.NativePtr);
            item.NativePtr = IntPtr.Zero;
        }

        private static void ValidateInput(AddObjectWindow input)
        {
            static void Require(bool condition, string message)
            {
                if (!condition) throw new ArgumentException(message);
            }
            static bool Finite(double value) => !double.IsNaN(value) && !double.IsInfinity(value);

            Require(!string.IsNullOrWhiteSpace(input.ObjName), "Назва об'єкта не може бути порожньою.");
            Require(Finite(input.ObjMass) && input.ObjMass > 0, "Маса має бути скінченним числом більшим за 0.");
            Require(Finite(input.X) && Finite(input.Y) && Finite(input.Z), "Координати мають бути скінченними числами.");
            Require(Finite(input.Speed) && input.Speed >= 0 && input.Speed <= 299792458,
                "Швидкість має бути в межах від 0 до швидкості світла.");
            Require(Finite(input.Val1) && input.Val1 > 0, "Радіус має бути скінченним числом більшим за 0.");
            if (input.SelectedType == "Star")
            {
                Require(Finite(input.Val2) && input.Val2 > 0, "Світність має бути більшою за 0.");
                Require(Finite(input.Val3) && input.Val3 > 0 && input.Val3 <= int.MaxValue && input.Val3 == Math.Truncate(input.Val3),
                    "Вік має бути цілим числом більшим за 0.");
            }
            else if (input.SelectedType == "Planet")
            {
                Require(input.DistanceFromStar >= 0, "Відстань до зорі не може бути від'ємною.");
                Require(input.SpinSpeed > 0, "Швидкість обертання має бути більшою за 0.");
                Require(Finite(input.Val3) && input.Val3 >= 0 && input.Val3 <= int.MaxValue && input.Val3 == Math.Truncate(input.Val3),
                    "Кількість супутників має бути цілим невід'ємним числом.");
            }
            else if (input.SelectedType == "Blackhole")
            {
                Require(Finite(input.Spin) && input.Spin >= 0 && input.Spin <= 1,
                    "Спін має бути в межах від 0 до 1.");
                Require(Finite(input.Val3), "Заряд має бути скінченним числом.");
            }
        }
    }

    public class AddObjectWindow : Window
    {
        public string SelectedType => ((ComboBoxItem)typeBox.SelectedItem).Content.ToString()!.Split(' ')[0];
        public string ObjName => nameBox.Text;
        public float ObjMass => float.Parse(massBox.Text.Replace(',', '.'), CultureInfo.InvariantCulture);
        
        public float X => float.Parse(xBox.Text.Replace(',', '.'), CultureInfo.InvariantCulture);
        public float Y => float.Parse(yBox.Text.Replace(',', '.'), CultureInfo.InvariantCulture);
        public float Z => float.Parse(zBox.Text.Replace(',', '.'), CultureInfo.InvariantCulture);
        public double Speed => double.Parse(speedBox.Text.Replace(',', '.'), CultureInfo.InvariantCulture);

        public float Val1 { get; private set; } 
        public float Val2 { get; private set; } 
        public double Spin => double.Parse(val2Box.Text.Replace(',', '.'), CultureInfo.InvariantCulture);
        public float Val3 { get; private set; } 
        public bool HasAtmosphere { get; private set; } 
        public int SpinSpeed { get; private set; } 
        public int DistanceFromStar { get; private set; }

        private ComboBox typeBox;
        private TextBox nameBox, massBox, xBox, yBox, zBox, speedBox, val1Box, val2Box, val3Box, spinBox, distanceBox;
        private ComboBox atmBox;
        private TextBlock lblVal1, lblVal2, lblVal3, lblSpin, lblDistance;

        public AddObjectWindow()
        {
            InitializeWindow("ORBITA // Додати новий об'єкт", "Альфа Центавра", "1.5");
        }

        public AddObjectWindow(string name, float mass, string type)
        {
            InitializeWindow("ORBITA // Редагувати об'єкт", name, mass.ToString(CultureInfo.InvariantCulture));
            foreach (ComboBoxItem item in typeBox.Items)
            {
                if (item.Content.ToString()!.Contains(type))
                {
                    typeBox.SelectedItem = item;
                    break;
                }
            }
            typeBox.IsEnabled = false;
        }

        private void InitializeWindow(string title, string defaultName, string defaultMass)
        {
            Title = title;
            Width = 450; Height = 720;
            WindowStartupLocation = WindowStartupLocation.CenterScreen;
            Background = new System.Windows.Media.SolidColorBrush(System.Windows.Media.Color.FromArgb(255, 10, 20, 12));

            ScrollViewer scroll = new ScrollViewer { VerticalScrollBarVisibility = ScrollBarVisibility.Auto };
            StackPanel panel = new StackPanel { Margin = new Thickness(20) };

            panel.Children.Add(new TextBlock { Text = "ТИП ОБ'ЄКТА:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 });
            typeBox = new ComboBox { Height = 30, Margin = new Thickness(0, 2, 0, 10) };
            typeBox.Items.Add(new ComboBoxItem { Content = "Star (Зірка)", IsSelected = true });
            typeBox.Items.Add(new ComboBoxItem { Content = "Planet (Планета)" });
            typeBox.Items.Add(new ComboBoxItem { Content = "Blackhole (Чорна діра)" });
            typeBox.SelectionChanged += (s, e) => UpdateFieldsLayout(SelectedType);
            panel.Children.Add(typeBox);

            panel.Children.Add(new TextBlock { Text = "НАЗВА:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 });
            nameBox = new TextBox { Text = defaultName, Height = 28, Margin = new Thickness(0, 2, 0, 10) };
            panel.Children.Add(nameBox);

            panel.Children.Add(new TextBlock { Text = "МАСА:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 });
            massBox = new TextBox { Text = defaultMass, Height = 28, Margin = new Thickness(0, 2, 0, 10) };
            panel.Children.Add(massBox);

            panel.Children.Add(new TextBlock { Text = "КООРДИНАТА X:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 });
            xBox = new TextBox { Text = "0.0", Height = 28, Margin = new Thickness(0, 2, 0, 10) };
            panel.Children.Add(xBox);

            panel.Children.Add(new TextBlock { Text = "КООРДИНАТА Y:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 });
            yBox = new TextBox { Text = "0.0", Height = 28, Margin = new Thickness(0, 2, 0, 10) };
            panel.Children.Add(yBox);

            panel.Children.Add(new TextBlock { Text = "КООРДИНАТА Z:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 });
            zBox = new TextBox { Text = "0.0", Height = 28, Margin = new Thickness(0, 2, 0, 10) };
            panel.Children.Add(zBox);

            panel.Children.Add(new TextBlock { Text = "ШВИДКІСТЬ (км/с):", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 });
            speedBox = new TextBox { Text = "10.5", Height = 28, Margin = new Thickness(0, 2, 0, 10) };
            panel.Children.Add(speedBox);

            lblVal1 = new TextBlock { Text = "РАДІУС:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 };
            val1Box = new TextBox { Text = "1.2", Height = 28, Margin = new Thickness(0, 2, 0, 10) };
            panel.Children.Add(lblVal1); panel.Children.Add(val1Box);

            lblVal2 = new TextBlock { Text = "СВІТНІСТЬ / ДИСТАНЦІЯ:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 };
            val2Box = new TextBox { Text = "10.0", Height = 28, Margin = new Thickness(0, 2, 0, 10) };
            
            atmBox = new ComboBox { Height = 28, Margin = new Thickness(0, 2, 0, 10), Visibility = Visibility.Collapsed };
            atmBox.Items.Add(new ComboBoxItem { Content = "True (Є атмосфера)", IsSelected = true });
            atmBox.Items.Add(new ComboBoxItem { Content = "False (Немає атмосфери)" });

            panel.Children.Add(lblVal2); 
            panel.Children.Add(val2Box); 
            panel.Children.Add(atmBox);

            lblDistance = new TextBlock { Text = "ВІДСТАНЬ ДО ЗОРІ:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10, Visibility = Visibility.Collapsed };
            distanceBox = new TextBox { Text = "150", Height = 28, Margin = new Thickness(0, 2, 0, 10), Visibility = Visibility.Collapsed };
            panel.Children.Add(lblDistance);
            panel.Children.Add(distanceBox);

            lblVal3 = new TextBlock { Text = "ВІК / СУПУТНИКИ / ЗАРЯД:", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10 };
            val3Box = new TextBox { Text = "100", Height = 28, Margin = new Thickness(0, 2, 0, 10) };
            panel.Children.Add(lblVal3); panel.Children.Add(val3Box);

            lblSpin = new TextBlock { Text = "ШВИДКІСТЬ ОБЕРТАННЯ (_SpinSpeed):", Foreground = System.Windows.Media.Brushes.Gray, FontSize = 10, Visibility = Visibility.Collapsed };
            spinBox = new TextBox { Text = "50", Height = 28, Margin = new Thickness(0, 2, 0, 15), Visibility = Visibility.Collapsed };
            panel.Children.Add(lblSpin); panel.Children.Add(spinBox);

            Button btnSave = new Button { 
                Content = "ЗБЕРЕГТИ", 
                Background = new System.Windows.Media.SolidColorBrush(System.Windows.Media.Color.FromArgb(255, 197, 237, 130)), 
                Foreground = System.Windows.Media.Brushes.Black,
                Height = 35, 
                FontWeight = FontWeights.Bold 
            };
            btnSave.Click += BtnSave_Click;
            panel.Children.Add(btnSave);

            scroll.Content = panel;
            Content = scroll;
            UpdateFieldsLayout("Star");
        }

        private void UpdateFieldsLayout(string type)
        {
            if (lblVal1 == null) return;
            if (type == "Star")
            {
                lblVal1.Text = "РАДІУС ЗІРКИ (_Radius):";
                lblVal2.Text = "СВІТНІСТЬ (_LightPower):";
                val2Box.Text = "10";
                val2Box.Visibility = Visibility.Visible;
                atmBox.Visibility = Visibility.Collapsed;
                lblVal3.Text = "ВІК (_Age):";
                lblVal3.Visibility = Visibility.Visible;
                val3Box.Visibility = Visibility.Visible;
                lblSpin.Visibility = Visibility.Collapsed;
                spinBox.Visibility = Visibility.Collapsed;
                lblDistance.Visibility = Visibility.Collapsed;
                distanceBox.Visibility = Visibility.Collapsed;
            }
            else if (type == "Planet")
            {
                lblVal1.Text = "РАДІУС ПЛАНЕТИ (_Radius):";
                lblVal2.Text = "АТМОСФЕРА (_HasAtmosfere):";
                val2Box.Visibility = Visibility.Collapsed;
                atmBox.Visibility = Visibility.Visible;
                lblVal3.Text = "СУПУТНИКИ (_SatelLitesCount):";
                lblVal3.Visibility = Visibility.Visible;
                val3Box.Visibility = Visibility.Visible;
                lblSpin.Visibility = Visibility.Visible;
                spinBox.Visibility = Visibility.Visible;
                lblDistance.Visibility = Visibility.Visible;
                distanceBox.Visibility = Visibility.Visible;
            }
            else if (type == "Blackhole")
            {
                lblVal1.Text = "ГОРИЗОНТ ПОДІЙ (_EvenHorizonRadius):";
                lblVal2.Text = "СПІН (0–1):";
                val2Box.Visibility = Visibility.Visible;
                val2Box.Text = "0.5";
                atmBox.Visibility = Visibility.Collapsed;
                lblDistance.Visibility = Visibility.Collapsed;
                distanceBox.Visibility = Visibility.Collapsed;
                lblVal3.Text = "ЕЛЕКТРИЧНИЙ ЗАРЯД (_Charge):";
                lblVal3.Visibility = Visibility.Visible;
                val3Box.Visibility = Visibility.Visible;
                lblSpin.Visibility = Visibility.Collapsed;
                spinBox.Visibility = Visibility.Collapsed;
            }
        }

        private void BtnSave_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                Val1 = float.Parse(val1Box.Text.Replace(',', '.'), CultureInfo.InvariantCulture);
                if (SelectedType != "Planet")
                {
                    Val2 = float.Parse(val2Box.Text.Replace(',', '.'), CultureInfo.InvariantCulture);
                }
                else
                {
                    HasAtmosphere = atmBox.SelectedIndex == 0;
                    int.TryParse(spinBox.Text, out int spin);
                    SpinSpeed = spin;
                    DistanceFromStar = int.Parse(distanceBox.Text, CultureInfo.InvariantCulture);
                }
                Val3 = float.Parse(val3Box.Text.Replace(',', '.'), CultureInfo.InvariantCulture);

                    DialogResult = true;
                    Close();
            }
            catch (Exception ex)
            {
                MessageBox.Show("Помилка у форматі полів: " + ex.Message, "Помилка", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }
    }
}
