
use serde_json::Value;

use zed_extension_api::{
    self as zed,
    DebugAdapterBinary,
    DebugTaskDefinition,
    StartDebuggingRequestArguments,
    StartDebuggingRequestArgumentsRequest,
    Worktree,
};

struct BennuGDExtension;

impl zed::Extension for BennuGDExtension {
    fn new() -> Self {
        Self
    }

    fn get_dap_binary(
        &mut self,
        adapter_name: String,
        config: DebugTaskDefinition,
        user_provided_debug_adapter_path: Option<String>,
        worktree: &Worktree,
    ) -> Result<DebugAdapterBinary, String> {
        if adapter_name != "bennugd" {
            return Err(format!("Unknown debug adapter: {adapter_name}"));
        }

        let adapter_config: Value = serde_json::from_str(&config.config)
            .map_err(|error| {
                format!("Invalid BennuGD debug configuration: {error}")
            })?;

        let configured_path = user_provided_debug_adapter_path.or_else(|| {
            adapter_config
                .get("adapterPath")
                .and_then(Value::as_str)
                .map(str::to_owned)
        });

        let command = match configured_path {
            Some(path) if !path.trim().is_empty() => path,
            Some(_) => {
                return Err(
                    "The configured adapterPath is empty.".to_string()
                );
            }
            None => worktree.which("bgdi-dap").ok_or_else(|| {
                "Could not find 'bgdi-dap' on PATH. Set adapterPath in the debug configuration.".to_string()
            })?,
        };

        let request = parse_request(&adapter_config)?;

        Ok(DebugAdapterBinary {
            command: Some(command),
            arguments: Vec::new(),
            envs: Vec::new(),
            cwd: None,
            connection: None,
            request_args: StartDebuggingRequestArguments {
                configuration: adapter_config.to_string(),
                request,
            },
        })
    }

    fn dap_request_kind(
        &mut self,
        adapter_name: String,
        config: Value,
    ) -> Result<StartDebuggingRequestArgumentsRequest, String> {
        if adapter_name != "bennugd" {
            return Err(format!("Unknown debug adapter: {adapter_name}"));
        }

        parse_request(&config)
    }
}

fn parse_request(
    config: &Value,
) -> Result<StartDebuggingRequestArgumentsRequest, String> {
    match config.get("request").and_then(Value::as_str) {
        Some("launch") => {
            Ok(StartDebuggingRequestArgumentsRequest::Launch)
        }
        Some("attach") => {
            Ok(StartDebuggingRequestArgumentsRequest::Attach)
        }
        Some(other) => Err(format!(
            "Unsupported BennuGD request: {other}"
        )),
        None => Err(
            "Missing required 'request' field (expected 'launch' or 'attach').".to_string()
        ),
    }
}

zed::register_extension!(BennuGDExtension);
