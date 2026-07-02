using UnityEditor.Build;
using UnityEditor.Build.Reporting;
using UnityEngine;
using System.IO;
using System.Runtime.InteropServices;
using System;
using UnityEditor;

public class MyCustomBuildProcessor : IPostprocessBuildWithReport
{
    int IOrderedCallback.callbackOrder { get { return int.MaxValue; } }


    public delegate void LogDelegate( IntPtr message, int iSize );

    [DllImport( "EasyObfuscation" )]
    public static extern void EncryptionCode( IntPtr path );

    [DllImport( "EasyObfuscation" )]
    public static extern void SetDisplayLog( LogDelegate log );

    [DllImport( "EasyObfuscation" )]
    public static extern void OverrideLoader( IntPtr path );


    [MenuItem( "Tools/EasyObfuscation/Test" )]
    public static void Test( )
    {
        try
        {
            SetDisplayLog( LogMessageFromCpp );
            OverrideLoader( Marshal.StringToHGlobalAnsi( "D:\\ChenJCWorkSpace\\U3dPublish\\150" ) );
            Debug.Log( "Gọi thành công" );
        }
        catch ( Exception e )
        {
            Debug.Log( "Gọi thất bại" );
            Debug.LogError( e );
        }
    }

    public static void LogMessageFromCpp( IntPtr message, int iSize )
    {
        Debug.Log( Marshal.PtrToStringAnsi( message, iSize ) );
    }

    void IPostprocessBuildWithReport.OnPostprocessBuild( BuildReport report )
    {
        SetDisplayLog( LogMessageFromCpp );

        if ( report.summary.platform == UnityEditor.BuildTarget.Android )
        {
            EncryptionCode( Marshal.StringToHGlobalAnsi( report.summary.outputPath ) );
            OverrideLoader( Marshal.StringToHGlobalAnsi( report.summary.outputPath ) );
        }
        else if ( report.summary.platform == UnityEditor.BuildTarget.iOS )
        {

        }
        Debug.Log( "Thực hiện quy trình mở rộng hoàn tất" );
    }

}
