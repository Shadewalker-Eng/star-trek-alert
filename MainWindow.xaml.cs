using System;
using System.IO;
using System.Runtime.InteropServices;
using Microsoft.UI.Windowing;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Automation;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Media.Animation;
using Windows.UI;
using Microsoft.UI.Xaml.Media.Imaging;
using Windows.Graphics;
using Windows.Media.Core;
using Windows.Media.Playback;
using Windows.Storage.Streams;

namespace StarTrekAlert;

public sealed partial class MainWindow : Window
{
    public MainWindow()
    {
        InitializeComponent();
        Closed += (_, _) =>
        {
            StopAlertSound();
            alertPlayer?.Dispose();
        };
        AppWindow.Resize(new SizeInt32(790, 750));
        var titleBar = AppWindow.TitleBar;
        if (ExtractIconEx(Environment.ProcessPath!, 0, nint.Zero, out windowIcon, 1) == 1 && windowIcon != nint.Zero)
        {
            AppWindow.SetIcon(Microsoft.UI.Win32Interop.GetIconIdFromIcon(windowIcon));
            titleBar.IconShowOptions = IconShowOptions.ShowIconAndSystemMenu;
            Closed += (_, _) => DestroyIcon(windowIcon);
        }
        var background = Windows.UI.Color.FromArgb(255, 0, 0, 0);
        titleBar.BackgroundColor = background;
        titleBar.InactiveBackgroundColor = background;
        titleBar.ButtonBackgroundColor = background;
        titleBar.ButtonInactiveBackgroundColor = background;
        titleBar.ForegroundColor = Microsoft.UI.Colors.White;
        titleBar.ButtonForegroundColor = Microsoft.UI.Colors.White;
        titleBar.InactiveForegroundColor = Microsoft.UI.Colors.LightGray;
        titleBar.ButtonInactiveForegroundColor = Microsoft.UI.Colors.LightGray;
        SelectAlert(GreenButton);
    }

    private Button? activeButton;
    private bool showingSelfDestruct;
    private nint windowIcon;
    private MediaPlayer? alertPlayer;
    private MediaSource? alertSource;
    private IRandomAccessStream? alertStream;

    [DllImport("shell32.dll", EntryPoint = "ExtractIconExW", CharSet = CharSet.Unicode)]
    private static extern uint ExtractIconEx(string file, int index, nint largeIcon, out nint smallIcon, uint count);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool DestroyIcon(nint icon);

    private void AlertClicked(object sender, RoutedEventArgs args)
    {
        var button = (Button)sender;
        SelectAlert(button);

        string sound = button == RedButton ? "voy_redalert.mp3"
            : button == YellowButton ? "alert16.mp3"
            : "computer_work_beep.mp3";
        PlayAlertSound(sound);
    }

    private void SelfDestructClicked(object sender, RoutedEventArgs args)
    {
        showingSelfDestruct = true;
        ApplyAlertColors(Color.FromArgb(255, 181, 31, 18));
        StatusText.Text = "SELF DESTRUCT";
        Title = "Star Trek Alert | Self Destruct";
        ShowAlertAnimation("AutoDestruct.gif", "Auto-Destruct countdown");
        PlayAlertSound("autodestructsequencearmed_ep.mp3");
    }

    private void PlayAlertSound(string sound)
    {
        StopAlertSound();
        if (alertPlayer is null)
        {
            alertPlayer = new MediaPlayer
            {
                AutoPlay = false,
                IsLoopingEnabled = false
            };
            alertPlayer.CommandManager.IsEnabled = false;
        }

        alertStream = typeof(MainWindow).Assembly
            .GetManifestResourceStream($"StarTrekAlert.Assets.{sound}")!
            .AsRandomAccessStream();
        alertSource = MediaSource.CreateFromStream(alertStream, "audio/mpeg");
        alertPlayer.Source = alertSource;
        alertPlayer.Play();
    }

    private void StopAlertSound()
    {
        if (alertPlayer is null) return;

        alertPlayer.Source = null;
        alertSource?.Dispose();
        alertStream?.Dispose();
        alertSource = null;
        alertStream = null;
    }

    private void SelectAlert(Button button)
    {
        if (activeButton == button && !showingSelfDestruct) return;
        showingSelfDestruct = false;
        if (activeButton is not null)
        {
            activeButton.ClearValue(Control.BackgroundProperty);
        }
        var accent = ((SolidColorBrush)button.BorderBrush).Color;
        ApplyAlertColors(accent);
        button.Background = new SolidColorBrush(Darken(accent, 0.28));
        activeButton = button;
        string file = button == GreenButton ? "Green.gif"
            : button == YellowButton ? "Yellow.gif"
            : "Red.gif";

        string label = AutomationProperties.GetName(button);
        StatusText.Text = (string)button.Content;
        Title = $"Star Trek Alert | {label}";
        ShowAlertAnimation(file, label);
    }

    private void ApplyAlertColors(Color accent)
    {
        var frame = new SolidColorBrush(Darken(accent, 0.42));
        var runner = new SolidColorBrush(Darken(accent, 0.29));
        var dark = new SolidColorBrush(Darken(accent, 0.16));
        var signal = new SolidColorBrush(Darken(accent, 0.78));
        UpperRail.Background = dark;
        MiddleRail.Background = runner;
        HeaderElbow.Background = frame;
        HeaderRail.Background = frame;
        HeaderSegment.Background = runner;
        HeaderShort.Background = dark;
        HeaderEnd.Background = runner;
        HeaderTail.Background = frame;
        MainElbow.Background = frame;
        MainRunner.Background = frame;
        MainShort.Background = runner;
        MainMid.Background = dark;
        MainEnd.Background = runner;
        MainTail.Background = frame;
        MainSegment.Background = runner;
        LowerRail.Background = frame;
        Baseboard.Background = dark;
        DisplayFrame.BorderBrush = showingSelfDestruct ? signal : runner;
        HeaderBeacon.Fill = signal;
        HeaderPulse.Fill = signal;
        StatusText.Foreground = new SolidColorBrush(Color.FromArgb(255,
            (byte)(accent.R + (255 - accent.R) * 0.34),
            (byte)(accent.G + (255 - accent.G) * 0.34),
            (byte)(accent.B + (255 - accent.B) * 0.34)));
    }

    private static Color Darken(Color color, double factor) => Color.FromArgb(255,
        (byte)(color.R * factor), (byte)(color.G * factor), (byte)(color.B * factor));

    private void StartHeaderAnimation(object sender, RoutedEventArgs args)
    {
        var root = (FrameworkElement)sender;
        if (new Windows.UI.ViewManagement.UISettings().AnimationsEnabled)
        {
            ((Storyboard)root.Resources["HeaderAnimation"]).Begin();
        }
    }

    private void ShowAlertAnimation(string file, string label)
    {
        if (AlertImage.Source is BitmapImage previous)
        {
            previous.Stop();
        }

        AutomationProperties.SetName(AlertImage, label);
        AlertImage.Source = LoadBitmap(file, autoPlay: true);
    }

    private static BitmapImage LoadBitmap(string file, bool autoPlay)
    {
        using var asset = typeof(MainWindow).Assembly
            .GetManifestResourceStream($"StarTrekAlert.Assets.{file}")!;
        using var source = asset.AsRandomAccessStream();
        var bitmap = new BitmapImage { AutoPlay = autoPlay };
        bitmap.SetSource(source);
        return bitmap;
    }

}






